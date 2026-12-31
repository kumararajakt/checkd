#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include "appsettings.h"

class TestAppSettings : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void testCloseToTray();
    void testAutostart();
    void testLastSelectedListId();
#ifdef CHECKD_UI_KIRIGAMI
    void testQmlGeneralSettingsPage();
#endif
    void cleanupTestCase();

private:
    QTemporaryDir m_configDir;
    QByteArray m_prevXdgConfigHome;
    bool m_hadPrevXdgConfigHome = false;
    QString m_autostartFile;
};

void TestAppSettings::initTestCase()
{
    QVERIFY(m_configDir.isValid());
    m_hadPrevXdgConfigHome = qEnvironmentVariableIsSet("XDG_CONFIG_HOME");
    if (m_hadPrevXdgConfigHome) {
        m_prevXdgConfigHome = qgetenv("XDG_CONFIG_HOME");
    }
    qputenv("XDG_CONFIG_HOME", m_configDir.path().toUtf8());

    QCoreApplication::setOrganizationName(QStringLiteral("kumar_test"));
    QCoreApplication::setApplicationName(QStringLiteral("checkd_test"));

    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    m_autostartFile = QDir(configDir).filePath(QStringLiteral("autostart/checkd.desktop"));
}

void TestAppSettings::testCloseToTray()
{
    AppSettings &settings = AppSettings::instance();
    QSignalSpy spy(&settings, &AppSettings::closeToTrayChanged);

    // Initial value should be true
    settings.setCloseToTray(true);
    QCOMPARE(settings.closeToTray(), true);

    // Toggle to false
    settings.setCloseToTray(false);
    QCOMPARE(settings.closeToTray(), false);
    QCOMPARE(spy.count(), 1);

    // Setting same value shouldn't emit signal
    settings.setCloseToTray(false);
    QCOMPARE(spy.count(), 1);

    // Restore to true
    settings.setCloseToTray(true);
    QCOMPARE(settings.closeToTray(), true);
    QCOMPARE(spy.count(), 2);
}

void TestAppSettings::testAutostart()
{
    AppSettings &settings = AppSettings::instance();
    QSignalSpy spy(&settings, &AppSettings::autostartChanged);

    // Turn off first
    settings.setAutostart(false);
    QCOMPARE(settings.autostart(), false);
    QCOMPARE(QFile::exists(m_autostartFile), false);

    spy.clear();

    // Turn on
    settings.setAutostart(true);
    QCOMPARE(settings.autostart(), true);
    QCOMPARE(QFile::exists(m_autostartFile), true);
    QCOMPARE(spy.count(), 1);

    // Turn off
    settings.setAutostart(false);
    QCOMPARE(settings.autostart(), false);
    QCOMPARE(QFile::exists(m_autostartFile), false);
    QCOMPARE(spy.count(), 2);
}

void TestAppSettings::testLastSelectedListId()
{
    AppSettings &settings = AppSettings::instance();
    QSignalSpy spy(&settings, &AppSettings::lastSelectedListIdChanged);

    settings.setLastSelectedListId(QStringLiteral("test-uuid-1234"));
    QCOMPARE(settings.lastSelectedListId(), QStringLiteral("test-uuid-1234"));
    QCOMPARE(spy.count(), 1);

    // Setting same value shouldn't emit signal
    settings.setLastSelectedListId(QStringLiteral("test-uuid-1234"));
    QCOMPARE(spy.count(), 1);

    settings.setLastSelectedListId(QStringLiteral(""));
    QCOMPARE(settings.lastSelectedListId(), QStringLiteral(""));
    QCOMPARE(spy.count(), 2);
}

#ifdef CHECKD_UI_KIRIGAMI
void TestAppSettings::testQmlGeneralSettingsPage()
{
    qmlRegisterSingletonInstance<AppSettings>("org.checkd", 1, 0, "AppSettings", &AppSettings::instance());
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl::fromLocalFile(QStringLiteral(SOURCE_DIR "/src/kirigami/GeneralSettingsPage.qml")));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    QObject *obj = component.create();
    QVERIFY(obj != nullptr);
    QCOMPARE(obj->property("title").toString(), QStringLiteral("General"));
    delete obj;
}
#endif

void TestAppSettings::cleanupTestCase()
{
    if (QFile::exists(m_autostartFile)) {
        QFile::remove(m_autostartFile);
    }
    if (m_hadPrevXdgConfigHome) {
        qputenv("XDG_CONFIG_HOME", m_prevXdgConfigHome);
    } else {
        qunsetenv("XDG_CONFIG_HOME");
    }
}

QTEST_MAIN(TestAppSettings)
#include "tst_appsettings.moc"
