#include "secretstore.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDebug>
#include <QEventLoop>
#include <QMap>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

using SecretStringMap = QMap<QString, QString>;

struct FreedesktopSecret {
    QDBusObjectPath session;
    QByteArray parameters;
    QByteArray value;
    QString contentType;
};

Q_DECLARE_METATYPE(SecretStringMap)
Q_DECLARE_METATYPE(FreedesktopSecret)

static QDBusArgument &operator<<(QDBusArgument &arg, const FreedesktopSecret &s)
{
    arg.beginStructure();
    arg << s.session << s.parameters << s.value << s.contentType;
    arg.endStructure();
    return arg;
}

static const QDBusArgument &operator>>(const QDBusArgument &arg, FreedesktopSecret &s)
{
    arg.beginStructure();
    arg >> s.session >> s.parameters >> s.value >> s.contentType;
    arg.endStructure();
    return arg;
}

namespace SecretStoreInternal {

const QString kService = QStringLiteral("org.freedesktop.secrets");
const QString kServicePath = QStringLiteral("/org/freedesktop/secrets");
const QString kServiceIface = QStringLiteral("org.freedesktop.Secret.Service");
const QString kCollectionIface = QStringLiteral("org.freedesktop.Secret.Collection");
const QString kItemIface = QStringLiteral("org.freedesktop.Secret.Item");
const QString kSessionIface = QStringLiteral("org.freedesktop.Secret.Session");
const QString kPromptIface = QStringLiteral("org.freedesktop.Secret.Prompt");
const QString kAppAttribute = QStringLiteral("com.kumar.checkd");

std::optional<SecretStore::Backend> &testBackend()
{
    static std::optional<SecretStore::Backend> s_backend;
    return s_backend;
}

void ensureMetaTypesRegistered()
{
    static bool registered = false;
    if (!registered) {
        qDBusRegisterMetaType<SecretStringMap>();
        qDBusRegisterMetaType<FreedesktopSecret>();
        registered = true;
    }
}

class PromptWaiter : public QObject
{
    Q_OBJECT
public:
    explicit PromptWaiter(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

    bool waitForPrompt(QDBusConnection &bus, const QDBusObjectPath &promptPath, QDBusVariant *outResult = nullptr)
    {
        if (promptPath.path().isEmpty() || promptPath.path() == QLatin1String("/")) {
            return true;
        }

        QEventLoop loop;
        QTimer timeout;
        timeout.setSingleShot(true);

        m_completed = false;
        m_dismissed = true;

        bus.connect(kService,
                    promptPath.path(),
                    kPromptIface,
                    QStringLiteral("Completed"),
                    this,
                    SLOT(onCompleted(bool,QDBusVariant)));

        connect(this, &PromptWaiter::finished, &loop, &QEventLoop::quit);
        connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

        QDBusMessage call = QDBusMessage::createMethodCall(
            kService, promptPath.path(), kPromptIface, QStringLiteral("Prompt"));
        call << QString(); // window-id

        QDBusMessage reply = bus.call(call);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "SecretStore: Prompt() failed:" << reply.errorMessage();
            bus.disconnect(kService, promptPath.path(), kPromptIface, QStringLiteral("Completed"),
                           this, SLOT(onCompleted(bool,QDBusVariant)));
            return false;
        }

        if (!m_completed) {
            timeout.start(60000);
            loop.exec();
        }

        bus.disconnect(kService, promptPath.path(), kPromptIface, QStringLiteral("Completed"),
                       this, SLOT(onCompleted(bool,QDBusVariant)));

        if (!m_completed || m_dismissed) {
            return false;
        }

        if (outResult) {
            *outResult = m_result;
        }
        return true;
    }

Q_SIGNALS:
    void finished();

private Q_SLOTS:
    void onCompleted(bool dismissed, const QDBusVariant &result)
    {
        m_completed = true;
        m_dismissed = dismissed;
        m_result = result;
        Q_EMIT finished();
    }

private:
    bool m_completed = false;
    bool m_dismissed = true;
    QDBusVariant m_result;
};

class SessionGuard
{
public:
    SessionGuard(QDBusConnection &bus, const QDBusObjectPath &path)
        : m_bus(bus)
        , m_path(path)
    {
    }

    ~SessionGuard()
    {
        if (!m_path.path().isEmpty() && m_path.path() != QLatin1String("/")) {
            QDBusMessage msg = QDBusMessage::createMethodCall(
                kService, m_path.path(), kSessionIface, QStringLiteral("Close"));
            m_bus.call(msg, QDBus::NoBlock);
        }
    }

    const QDBusObjectPath &path() const { return m_path; }

private:
    QDBusConnection &m_bus;
    QDBusObjectPath m_path;
};

bool openPlainSession(QDBusConnection &bus, QDBusObjectPath &outSessionPath)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, kServicePath, kServiceIface, QStringLiteral("OpenSession"));
    msg << QStringLiteral("plain") << QVariant::fromValue(QDBusVariant(QString()));

    QDBusMessage reply = bus.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        qWarning() << "SecretStore: OpenSession failed:" << reply.errorMessage();
        return false;
    }

    outSessionPath = qdbus_cast<QDBusObjectPath>(reply.arguments().at(1));
    return !outSessionPath.path().isEmpty() && outSessionPath.path() != QLatin1String("/");
}

bool unlockObject(QDBusConnection &bus, const QDBusObjectPath &objectPath)
{
    QList<QDBusObjectPath> objects;
    objects.append(objectPath);

    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, kServicePath, kServiceIface, QStringLiteral("Unlock"));
    msg << QVariant::fromValue(objects);

    QDBusMessage reply = bus.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        qWarning() << "SecretStore: Unlock failed:" << reply.errorMessage();
        return false;
    }

    const QDBusObjectPath promptPath = qdbus_cast<QDBusObjectPath>(reply.arguments().at(1));
    if (!promptPath.path().isEmpty() && promptPath.path() != QLatin1String("/")) {
        PromptWaiter waiter;
        return waiter.waitForPrompt(bus, promptPath);
    }

    const QList<QDBusObjectPath> unlocked = qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().at(0));
    return unlocked.contains(objectPath);
}

QDBusObjectPath resolveDefaultCollection(QDBusConnection &bus)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, kServicePath, kServiceIface, QStringLiteral("ReadAlias"));
    msg << QStringLiteral("default");

    QDBusMessage reply = bus.call(msg);
    if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
        const QDBusObjectPath path = qdbus_cast<QDBusObjectPath>(reply.arguments().at(0));
        if (!path.path().isEmpty() && path.path() != QLatin1String("/")) {
            return path;
        }
    }

    // Create default collection if none exists yet
    QVariantMap props;
    props.insert(QStringLiteral("org.freedesktop.Secret.Collection.Label"), QStringLiteral("Default"));

    QDBusMessage createMsg = QDBusMessage::createMethodCall(
        kService, kServicePath, kServiceIface, QStringLiteral("CreateCollection"));
    createMsg << props << QStringLiteral("default");

    QDBusMessage createReply = bus.call(createMsg);
    if (createReply.type() != QDBusMessage::ReplyMessage || createReply.arguments().size() < 2) {
        qWarning() << "SecretStore: CreateCollection failed:" << createReply.errorMessage();
        return {};
    }

    QDBusObjectPath colPath = qdbus_cast<QDBusObjectPath>(createReply.arguments().at(0));
    const QDBusObjectPath promptPath = qdbus_cast<QDBusObjectPath>(createReply.arguments().at(1));
    if (!promptPath.path().isEmpty() && promptPath.path() != QLatin1String("/")) {
        PromptWaiter waiter;
        QDBusVariant result;
        if (!waiter.waitForPrompt(bus, promptPath, &result)) {
            return {};
        }
        colPath = qdbus_cast<QDBusObjectPath>(result.variant());
    }

    return colPath;
}

bool isCollectionLocked(QDBusConnection &bus, const QDBusObjectPath &collectionPath)
{
    QDBusInterface iface(kService, collectionPath.path(), kCollectionIface, bus);
    if (!iface.isValid()) {
        return false;
    }
    return iface.property("Locked").toBool();
}

SecretStringMap makeAttributes(const QString &key)
{
    SecretStringMap attrs;
    attrs.insert(QStringLiteral("application"), kAppAttribute);
    attrs.insert(QStringLiteral("key"), key);
    return attrs;
}

bool searchItems(QDBusConnection &bus,
                 const QString &key,
                 QList<QDBusObjectPath> &unlocked,
                 QList<QDBusObjectPath> &locked)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, kServicePath, kServiceIface, QStringLiteral("SearchItems"));
    msg << QVariant::fromValue(makeAttributes(key));

    QDBusMessage reply = bus.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        qWarning() << "SecretStore: SearchItems failed:" << reply.errorMessage();
        return false;
    }

    unlocked = qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().at(0));
    locked = qdbus_cast<QList<QDBusObjectPath>>(reply.arguments().at(1));
    return true;
}

} // namespace SecretStoreInternal

using namespace SecretStoreInternal;

void SecretStore::setBackendForTesting(std::optional<Backend> backend)
{
    testBackend() = std::move(backend);
}

bool SecretStore::store(const QString &key, const QString &label, const QString &value)
{
    if (auto &tb = testBackend(); tb.has_value() && tb->store) {
        return tb->store(key, label, value);
    }

    ensureMetaTypesRegistered();

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning() << "SecretStore: Session D-Bus is not connected; cannot store secret.";
        return false;
    }

    QDBusObjectPath sessionPath;
    if (!openPlainSession(bus, sessionPath)) {
        return false;
    }
    SessionGuard sessionGuard(bus, sessionPath);

    const QDBusObjectPath collectionPath = resolveDefaultCollection(bus);
    if (collectionPath.path().isEmpty() || collectionPath.path() == QLatin1String("/")) {
        qWarning() << "SecretStore: Could not resolve default keyring collection.";
        return false;
    }

    if (isCollectionLocked(bus, collectionPath) && !unlockObject(bus, collectionPath)) {
        qWarning() << "SecretStore: Could not unlock default keyring collection.";
        return false;
    }

    QVariantMap props;
    props.insert(QStringLiteral("org.freedesktop.Secret.Item.Label"), label);
    props.insert(QStringLiteral("org.freedesktop.Secret.Item.Attributes"),
                 QVariant::fromValue(makeAttributes(key)));

    FreedesktopSecret secret;
    secret.session = sessionGuard.path();
    secret.parameters = QByteArray();
    secret.value = value.toUtf8();
    secret.contentType = QStringLiteral("text/plain; charset=utf-8");

    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, collectionPath.path(), kCollectionIface, QStringLiteral("CreateItem"));
    msg << props << QVariant::fromValue(secret) << true; // replace = true

    QDBusMessage reply = bus.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
        qWarning() << "SecretStore: CreateItem failed:" << reply.errorMessage();
        return false;
    }

    const QDBusObjectPath itemPath = qdbus_cast<QDBusObjectPath>(reply.arguments().at(0));
    const QDBusObjectPath promptPath = qdbus_cast<QDBusObjectPath>(reply.arguments().at(1));

    if (!promptPath.path().isEmpty() && promptPath.path() != QLatin1String("/")) {
        PromptWaiter waiter;
        return waiter.waitForPrompt(bus, promptPath);
    }

    return !itemPath.path().isEmpty() && itemPath.path() != QLatin1String("/");
}

std::optional<QString> SecretStore::retrieve(const QString &key)
{
    if (auto &tb = testBackend(); tb.has_value() && tb->retrieve) {
        return tb->retrieve(key);
    }

    ensureMetaTypesRegistered();

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning() << "SecretStore: Session D-Bus is not connected; cannot retrieve secret.";
        return std::nullopt;
    }

    QList<QDBusObjectPath> unlocked;
    QList<QDBusObjectPath> locked;
    if (!searchItems(bus, key, unlocked, locked)) {
        return std::nullopt;
    }

    QDBusObjectPath itemPath;
    if (!unlocked.isEmpty()) {
        itemPath = unlocked.first();
    } else if (!locked.isEmpty()) {
        itemPath = locked.first();
        if (!unlockObject(bus, itemPath)) {
            qWarning() << "SecretStore: Could not unlock keyring item for key:" << key;
            return std::nullopt;
        }
    } else {
        return std::nullopt;
    }

    QDBusObjectPath sessionPath;
    if (!openPlainSession(bus, sessionPath)) {
        return std::nullopt;
    }
    SessionGuard sessionGuard(bus, sessionPath);

    QDBusMessage msg = QDBusMessage::createMethodCall(
        kService, itemPath.path(), kItemIface, QStringLiteral("GetSecret"));
    msg << QVariant::fromValue(sessionGuard.path());

    QDBusMessage reply = bus.call(msg);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        qWarning() << "SecretStore: GetSecret failed:" << reply.errorMessage();
        return std::nullopt;
    }

    const FreedesktopSecret secret = qdbus_cast<FreedesktopSecret>(reply.arguments().at(0));
    return QString::fromUtf8(secret.value);
}

bool SecretStore::remove(const QString &key)
{
    if (auto &tb = testBackend(); tb.has_value() && tb->remove) {
        return tb->remove(key);
    }

    ensureMetaTypesRegistered();

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return false;
    }

    QList<QDBusObjectPath> unlocked;
    QList<QDBusObjectPath> locked;
    if (!searchItems(bus, key, unlocked, locked)) {
        return false;
    }

    QList<QDBusObjectPath> allItems = unlocked;
    allItems.append(locked);

    bool allOk = true;
    for (const QDBusObjectPath &itemPath : std::as_const(allItems)) {
        QDBusMessage msg = QDBusMessage::createMethodCall(
            kService, itemPath.path(), kItemIface, QStringLiteral("Delete"));
        QDBusMessage reply = bus.call(msg);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            qWarning() << "SecretStore: Delete failed:" << reply.errorMessage();
            allOk = false;
            continue;
        }

        const QDBusObjectPath promptPath = qdbus_cast<QDBusObjectPath>(reply.arguments().at(0));
        if (!promptPath.path().isEmpty() && promptPath.path() != QLatin1String("/")) {
            PromptWaiter waiter;
            if (!waiter.waitForPrompt(bus, promptPath)) {
                allOk = false;
            }
        }
    }

    return allOk;
}

#include "secretstore.moc"
