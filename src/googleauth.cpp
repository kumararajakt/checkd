#include "googleauth.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>

#include "databasemanager.h"
#include "secretstore.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTextStream>

static const QString s_dbConn = QStringLiteral("google_auth_conn");
static const QString s_keyringKey = QStringLiteral("google_credentials");
static const QString s_keyringLabel = QStringLiteral("CheckD Google Calendar Sync");

static QString readEnvValue(const QString &key)
{
    QString envVal = qEnvironmentVariable(key.toUtf8().constData());
    if (!envVal.isEmpty()) {
        return envVal.trimmed().remove(QLatin1Char('\'')).remove(QLatin1Char('"'));
    }

    const QStringList paths = {
        QDir::currentPath() + QStringLiteral("/.env"),
        QCoreApplication::applicationDirPath() + QStringLiteral("/.env"),
        QDir::homePath() + QStringLiteral("/.config/checkd/.env")
    };

    for (const QString &path : paths) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                const QString line = in.readLine().trimmed();
                if (line.startsWith(QLatin1Char('#')) || !line.contains(QLatin1Char('='))) {
                    continue;
                }
                const int eqIdx = line.indexOf(QLatin1Char('='));
                const QString k = line.left(eqIdx).trimmed();
                if (k == key) {
                    QString v = line.mid(eqIdx + 1).trimmed();
                    if ((v.startsWith(QLatin1Char('\'')) && v.endsWith(QLatin1Char('\''))) ||
                        (v.startsWith(QLatin1Char('"')) && v.endsWith(QLatin1Char('"')))) {
                        v = v.mid(1, v.length() - 2);
                    }
                    return v;
                }
            }
        }
    }

    return QString();
}

QString GoogleAuth::defaultClientId()
{
#ifdef CHECKD_GOOGLE_CLIENT_ID
    const QString embedded = QStringLiteral(CHECKD_GOOGLE_CLIENT_ID).trimmed();
    if (!embedded.isEmpty()) {
        return embedded;
    }
#endif
    QString custom = readEnvValue(QStringLiteral("CLIENT_ID"));
    if (custom.isEmpty()) {
        custom = readEnvValue(QStringLiteral("GOOGLE_CLIENT_ID"));
    }
    return custom;
}

QString GoogleAuth::defaultClientSecret()
{
#ifdef CHECKD_GOOGLE_CLIENT_SECRET
    const QString embedded = QStringLiteral(CHECKD_GOOGLE_CLIENT_SECRET).trimmed();
    if (!embedded.isEmpty()) {
        return embedded;
    }
#endif
    QString custom = readEnvValue(QStringLiteral("CLIENT_SECRET"));
    if (custom.isEmpty()) {
        custom = readEnvValue(QStringLiteral("GOOGLE_CLIENT_SECRET"));
    }
    return custom;
}

bool GoogleAuth::isAvailable()
{
    return !defaultClientId().isEmpty() && !defaultClientSecret().isEmpty();
}

static QString generateRandomBase64Url(int byteCount)
{
    QByteArray bytes(byteCount, Qt::Uninitialized);
    QRandomGenerator *rng = QRandomGenerator::system();
    for (int i = 0; i < byteCount; i += 4) {
        const quint32 val = rng->generate();
        const int chunk = qMin(4, byteCount - i);
        for (int b = 0; b < chunk; ++b) {
            bytes[i + b] = static_cast<char>((val >> (b * 8)) & 0xFF);
        }
    }
    return QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString GoogleAuth::generateCodeVerifier()
{
    return generateRandomBase64Url(32);
}

QString GoogleAuth::computeCodeChallenge(const QString &verifier)
{
    const QByteArray hash = QCryptographicHash::hash(verifier.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString GoogleAuth::generateOAuthState()
{
    return generateRandomBase64Url(24);
}

GoogleAuth &GoogleAuth::instance()
{
    static GoogleAuth s_instance;
    return s_instance;
}

GoogleAuth::GoogleAuth(QObject *parent)
    : QObject(parent)
{
    loadCredentials();
}

GoogleAuth::~GoogleAuth()
{
    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }
}

bool GoogleAuth::isSignedIn() const
{
    return !m_refreshToken.isEmpty() || (!m_accessToken.isEmpty() && m_tokenExpiry > QDateTime::currentSecsSinceEpoch());
}

QString GoogleAuth::accountEmail() const
{
    return m_accountEmail;
}

bool GoogleAuth::isAuthorizing() const
{
    return m_authorizing;
}

void GoogleAuth::reloadCredentials()
{
    loadCredentials();
    Q_EMIT signedInChanged();
    Q_EMIT accountEmailChanged();
}

bool GoogleAuth::persistRefreshCredentialsToKeyring() const
{
    if (m_refreshToken.isEmpty()) {
        return false;
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("refresh_token"), m_refreshToken);
    if (!m_accountEmail.isEmpty()) {
        obj.insert(QStringLiteral("account_email"), m_accountEmail);
    }

    const QString payload = QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
    return SecretStore::store(s_keyringKey, s_keyringLabel, payload);
}

void GoogleAuth::cleanupLegacyDbCredentials(bool includeRefreshToken)
{
    const QString dbPath = DatabaseManager::instance().databasePath();
    if (dbPath.isEmpty()) {
        return;
    }

    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), s_dbConn);
        db.setDatabaseName(dbPath);
        if (db.open()) {
            QSqlQuery q(db);
            if (includeRefreshToken) {
                q.exec(QStringLiteral("DELETE FROM sync_state WHERE key LIKE 'google_%'"));
            } else {
                q.exec(QStringLiteral("DELETE FROM sync_state WHERE key IN ('google_access_token', 'google_token_expiry')"));
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(s_dbConn);
}

void GoogleAuth::loadCredentials()
{
    // Access token and expiry are always kept in memory only.
    m_accessToken.clear();
    m_tokenExpiry = 0;
    m_refreshToken.clear();
    m_accountEmail.clear();

    if (const auto stored = SecretStore::retrieve(s_keyringKey); stored.has_value() && !stored->isEmpty()) {
        const QJsonDocument doc = QJsonDocument::fromJson(stored->toUtf8());
        if (doc.isObject()) {
            const QJsonObject obj = doc.object();
            m_refreshToken = obj.value(QStringLiteral("refresh_token")).toString();
            m_accountEmail = obj.value(QStringLiteral("account_email")).toString();
        } else {
            // Plain token fallback if stored as raw string
            m_refreshToken = *stored;
        }
        cleanupLegacyDbCredentials(true);
        return;
    }

    // One-time migration from legacy SQLite sync_state rows
    const QString dbPath = DatabaseManager::instance().databasePath();
    if (dbPath.isEmpty()) {
        return;
    }

    QString legacyRefreshToken;
    QString legacyEmail;
    bool hasAnyLegacyRows = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), s_dbConn);
        db.setDatabaseName(dbPath);
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec(QStringLiteral("SELECT key, value FROM sync_state WHERE key LIKE 'google_%'"))) {
                while (q.next()) {
                    hasAnyLegacyRows = true;
                    const QString k = q.value(0).toString();
                    const QString v = q.value(1).toString();
                    if (k == QStringLiteral("google_refresh_token")) {
                        legacyRefreshToken = v;
                    } else if (k == QStringLiteral("google_account_email")) {
                        legacyEmail = v;
                    }
                }
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(s_dbConn);

    if (!legacyRefreshToken.isEmpty()) {
        m_refreshToken = legacyRefreshToken;
        m_accountEmail = legacyEmail;
        const bool migrated = persistRefreshCredentialsToKeyring();
        // Always purge access_token/expiry from SQLite; purge refresh_token/email once migrated.
        cleanupLegacyDbCredentials(migrated);
    } else if (hasAnyLegacyRows) {
        cleanupLegacyDbCredentials(true);
    }
}

void GoogleAuth::saveCredentials(const QString &accessToken, const QString &refreshToken, qint64 expiry, const QString &email)
{
    // Keep access token and expiry in memory only (never stored in SQLite or keyring).
    m_accessToken = accessToken;
    m_tokenExpiry = expiry;

    bool keyringDirty = false;
    if (!refreshToken.isEmpty() && refreshToken != m_refreshToken) {
        m_refreshToken = refreshToken;
        keyringDirty = true;
    }
    if (!email.isEmpty() && email != m_accountEmail) {
        m_accountEmail = email;
        keyringDirty = true;
    }

    if (keyringDirty && !m_refreshToken.isEmpty()) {
        if (!persistRefreshCredentialsToKeyring()) {
            qWarning() << "GoogleAuth: Failed to store refresh credentials in secret keyring; session will remain in memory only.";
        }
    }

    cleanupLegacyDbCredentials(true);

    Q_EMIT signedInChanged();
    Q_EMIT accountEmailChanged();
}

void GoogleAuth::clearCredentials()
{
    m_accessToken.clear();
    m_refreshToken.clear();
    m_tokenExpiry = 0;
    m_accountEmail.clear();

    SecretStore::remove(s_keyringKey);
    cleanupLegacyDbCredentials(true);

    Q_EMIT signedInChanged();
    Q_EMIT accountEmailChanged();
}

void GoogleAuth::startSignIn()
{
    if (m_authorizing) {
        return;
    }

    if (!isAvailable()) {
        Q_EMIT authError(tr("Google Sync is not configured (Client ID missing)."));
        return;
    }

    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }

    m_server = new QTcpServer(this);
    if (!m_server->listen(QHostAddress::LocalHost, 0)) {
        Q_EMIT authError(tr("Unable to start local authentication listener."));
        m_server->deleteLater();
        m_server = nullptr;
        return;
    }

    m_authorizing = true;
    Q_EMIT authorizingChanged();

    connect(m_server, &QTcpServer::newConnection, this, &GoogleAuth::onNewConnection);

    const quint16 port = m_server->serverPort();
    const QString redirectUri = QStringLiteral("http://127.0.0.1:%1").arg(port);

    m_codeVerifier = generateCodeVerifier();
    m_oauthState = generateOAuthState();
    const QString codeChallenge = computeCodeChallenge(m_codeVerifier);

    QUrl authUrl(QStringLiteral("https://accounts.google.com/o/oauth2/v2/auth"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), defaultClientId());
    query.addQueryItem(QStringLiteral("redirect_uri"), redirectUri);
    query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
    query.addQueryItem(QStringLiteral("scope"), QStringLiteral("https://www.googleapis.com/auth/calendar https://www.googleapis.com/auth/userinfo.email"));
    query.addQueryItem(QStringLiteral("access_type"), QStringLiteral("offline"));
    query.addQueryItem(QStringLiteral("prompt"), QStringLiteral("consent"));
    query.addQueryItem(QStringLiteral("code_challenge"), codeChallenge);
    query.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
    query.addQueryItem(QStringLiteral("state"), m_oauthState);
    authUrl.setQuery(query);

    QDesktopServices::openUrl(authUrl);
}

void GoogleAuth::onNewConnection()
{
    if (!m_server) {
        return;
    }

    QTcpSocket *socket = m_server->nextPendingConnection();
    if (!socket) {
        return;
    }

    connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
        const QByteArray req = socket->readAll();
        const QString reqStr = QString::fromUtf8(req);

        // Read request line, e.g., "GET /?code=4/0A...&state=... HTTP/1.1"
        const int firstLineEnd = reqStr.indexOf(QLatin1String("\r\n"));
        const QString firstLine = firstLineEnd != -1 ? reqStr.left(firstLineEnd) : reqStr;
        const QStringList parts = firstLine.split(QLatin1Char(' '));

        QUrl url;
        QString authCode;
        QString error;
        QString state;
        if (parts.size() >= 2) {
            url = QUrl(parts[1]);
            QUrlQuery query(url.query());
            authCode = query.queryItemValue(QStringLiteral("code"));
            error = query.queryItemValue(QStringLiteral("error"));
            state = query.queryItemValue(QStringLiteral("state"));
        }

        // Ignore browser auxiliary requests such as /favicon.ico without closing the callback server
        if (url.path() != QLatin1String("/") && !url.path().isEmpty()) {
            const QByteArray notFound = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
            socket->setParent(nullptr);
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            socket->write(notFound);
            socket->flush();
            socket->disconnectFromHost();
            return;
        }

        const bool stateValid = !m_oauthState.isEmpty() && state == m_oauthState;
        m_oauthState.clear();

        if (!stateValid && error.isEmpty()) {
            authCode.clear();
            error = tr("Invalid authentication state.");
        }

        const quint16 port = m_server ? m_server->serverPort() : 0;
        const QString redirectUri = QStringLiteral("http://127.0.0.1:%1").arg(port);

        QByteArray body;
        if (!authCode.isEmpty() && stateValid) {
            body = "<!DOCTYPE html><html><head><meta charset='utf-8'><title>CheckD</title>"
                   "<style>body{font-family:sans-serif;text-align:center;padding:50px;background:#1a1b26;color:#c0caf5;}"
                   "h1{color:#7aa2f7;}p{font-size:16px;}</style></head>"
                   "<body><h1>Authentication Successful</h1><p>You can close this browser tab and return to CheckD.</p></body></html>";
        } else {
            const QString escapedError = (error.isEmpty() ? tr("Authentication canceled.") : error).toHtmlEscaped();
            body = "<!DOCTYPE html><html><head><meta charset='utf-8'><title>CheckD</title>"
                   "<style>body{font-family:sans-serif;text-align:center;padding:50px;background:#1a1b26;color:#c0caf5;}"
                   "h1{color:#f7768e;}p{font-size:16px;}</style></head>"
                   "<body><h1>Authentication Failed</h1><p>Error: " + escapedError.toUtf8() + "</p></body></html>";
        }

        QByteArray resp = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: "
                          + QByteArray::number(body.size()) + "\r\n\r\n" + body;

        socket->setParent(nullptr);
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        socket->write(resp);
        socket->flush();
        socket->disconnectFromHost();

        if (m_server) {
            m_server->close();
            m_server->deleteLater();
            m_server = nullptr;
        }

        if (!authCode.isEmpty() && stateValid) {
            exchangeCodeForTokens(authCode, redirectUri);
        } else {
            m_codeVerifier.clear();
            m_authorizing = false;
            Q_EMIT authorizingChanged();
            Q_EMIT authError(error.isEmpty() ? tr("Authentication canceled.") : error);
        }
    });
}

void GoogleAuth::exchangeCodeForTokens(const QString &code, const QString &redirectUri)
{
    QUrl tokenUrl(QStringLiteral("https://oauth2.googleapis.com/token"));
    QNetworkRequest request(tokenUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));

    QUrlQuery params;
    params.addQueryItem(QStringLiteral("code"), code);
    params.addQueryItem(QStringLiteral("client_id"), defaultClientId());
    params.addQueryItem(QStringLiteral("client_secret"), defaultClientSecret());
    params.addQueryItem(QStringLiteral("redirect_uri"), redirectUri);
    params.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("authorization_code"));
    if (!m_codeVerifier.isEmpty()) {
        params.addQueryItem(QStringLiteral("code_verifier"), m_codeVerifier);
        m_codeVerifier.clear();
    }

    QNetworkReply *reply = m_nam.post(request, params.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_authorizing = false;
        Q_EMIT authorizingChanged();

        if (reply->error() != QNetworkReply::NoError) {
            const QString err = QString::fromUtf8(reply->readAll());
            qWarning() << "Token exchange error:" << err;
            Q_EMIT authError(tr("Failed to obtain tokens from Google."));
            return;
        }

        const QByteArray data = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isObject()) {
            Q_EMIT authError(tr("Invalid token response."));
            return;
        }

        const QJsonObject obj = doc.object();
        const QString accessToken = obj.value(QStringLiteral("access_token")).toString();
        const QString refreshToken = obj.value(QStringLiteral("refresh_token")).toString();
        const qint64 expiresIn = obj.value(QStringLiteral("expires_in")).toInteger(3600);
        const qint64 expiry = QDateTime::currentSecsSinceEpoch() + expiresIn;

        fetchUserInfo(accessToken, refreshToken, expiry);
    });
}

void GoogleAuth::fetchUserInfo(const QString &accessToken, const QString &refreshToken, qint64 expiry)
{
    QUrl userUrl(QStringLiteral("https://www.googleapis.com/oauth2/v2/userinfo"));
    QNetworkRequest request(userUrl);
    request.setRawHeader("Authorization", "Bearer " + accessToken.toUtf8());

    QNetworkReply *reply = m_nam.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, accessToken, refreshToken, expiry]() {
        reply->deleteLater();

        QString email;
        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            if (doc.isObject()) {
                email = doc.object().value(QStringLiteral("email")).toString();
            }
        }

        saveCredentials(accessToken, refreshToken, expiry, email);
        Q_EMIT authSuccess();
    });
}

void GoogleAuth::signOut()
{
    clearCredentials();
}

void GoogleAuth::getValidAccessToken(std::function<void(bool success, const QString &token)> callback)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (!m_accessToken.isEmpty() && m_tokenExpiry > (now + 60)) {
        callback(true, m_accessToken);
        return;
    }

    if (m_refreshToken.isEmpty()) {
        callback(false, QString());
        return;
    }

    QUrl tokenUrl(QStringLiteral("https://oauth2.googleapis.com/token"));
    QNetworkRequest request(tokenUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));

    QUrlQuery params;
    params.addQueryItem(QStringLiteral("client_id"), defaultClientId());
    params.addQueryItem(QStringLiteral("client_secret"), defaultClientSecret());
    params.addQueryItem(QStringLiteral("refresh_token"), m_refreshToken);
    params.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("refresh_token"));

    QNetworkReply *reply = m_nam.post(request, params.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "Token refresh error:" << reply->readAll();
            callback(false, QString());
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) {
            callback(false, QString());
            return;
        }

        const QJsonObject obj = doc.object();
        const QString accessToken = obj.value(QStringLiteral("access_token")).toString();
        const QString rotatedRefreshToken = obj.value(QStringLiteral("refresh_token")).toString();
        const qint64 expiresIn = obj.value(QStringLiteral("expires_in")).toInteger(3600);
        const qint64 expiry = QDateTime::currentSecsSinceEpoch() + expiresIn;

        // Keep refreshed access token in memory only; update keyring only if refresh_token rotated.
        m_accessToken = accessToken;
        m_tokenExpiry = expiry;
        if (!rotatedRefreshToken.isEmpty() && rotatedRefreshToken != m_refreshToken) {
            m_refreshToken = rotatedRefreshToken;
            if (!persistRefreshCredentialsToKeyring()) {
                qWarning() << "GoogleAuth: Failed to update rotated refresh token in secret keyring.";
            }
        }
        callback(true, accessToken);
    });
}
