#include <QTest>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlQuery>
#include "databasemanager.h"
#include "googleauth.h"
#include "secretstore.h"
#include "syncmanager.h"

class TestSyncManager : public QObject
{
    Q_OBJECT

private:
    QHash<QString, QString> m_mockKeyring;

    void installMockKeyring() {
        m_mockKeyring.clear();
        SecretStore::Backend backend;
        backend.store = [this](const QString &key, const QString &, const QString &value) {
            m_mockKeyring.insert(key, value);
            return true;
        };
        backend.retrieve = [this](const QString &key) -> std::optional<QString> {
            if (m_mockKeyring.contains(key)) {
                return m_mockKeyring.value(key);
            }
            return std::nullopt;
        };
        backend.remove = [this](const QString &key) {
            m_mockKeyring.remove(key);
            return true;
        };
        SecretStore::setBackendForTesting(std::move(backend));
    }

    int countGoogleDbRows() const {
        int count = 0;
        const QString conn = QStringLiteral("tst_sync_check_conn");
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
            db.setDatabaseName(DatabaseManager::instance().databasePath());
            if (db.open()) {
                QSqlQuery q(db);
                if (q.exec(QStringLiteral("SELECT COUNT(*) FROM sync_state WHERE key LIKE 'google_%'")) && q.next()) {
                    count = q.value(0).toInt();
                }
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(conn);
        return count;
    }

private Q_SLOTS:
    void initTestCase() {
        m_tempDir = std::make_unique<QTemporaryDir>();
        QVERIFY(m_tempDir->isValid());

        const QString dbPath = m_tempDir->filePath(QStringLiteral("test_sync.db"));
        QVERIFY(DatabaseManager::instance().initialize(dbPath));

        installMockKeyring();
        GoogleAuth::instance().reloadCredentials();
    }

    void testDefaultCredentials() {
#if defined(CHECKD_GOOGLE_CLIENT_ID) && defined(CHECKD_GOOGLE_CLIENT_SECRET)
        QCOMPARE(GoogleAuth::defaultClientId(), QStringLiteral(CHECKD_GOOGLE_CLIENT_ID));
        QCOMPARE(GoogleAuth::defaultClientSecret(), QStringLiteral(CHECKD_GOOGLE_CLIENT_SECRET));
        QVERIFY(GoogleAuth::isAvailable());
        QVERIFY(SyncManager::instance().isAvailable());
#else
        if (qEnvironmentVariableIsEmpty("CLIENT_ID") && qEnvironmentVariableIsEmpty("GOOGLE_CLIENT_ID")) {
            QVERIFY(GoogleAuth::defaultClientId().isEmpty());
            QVERIFY(!GoogleAuth::isAvailable());
            QVERIFY(!SyncManager::instance().isAvailable());
        }
#endif
    }

    void testInitialStateNotSignedIn() {
        GoogleAuth::instance().signOut();
        QVERIFY(!GoogleAuth::instance().isSignedIn());
        QVERIFY(!SyncManager::instance().isSignedIn());
        QVERIFY(!SyncManager::instance().isSyncing());
    }

    void testSyncWhenNotSignedIn() {
        QSignalSpy errorSpy(&SyncManager::instance(), &SyncManager::lastErrorChanged);
        QSignalSpy finishSpy(&SyncManager::instance(), &SyncManager::syncFinished);

        SyncManager::instance().sync();

        QVERIFY(errorSpy.count() >= 1);
        QCOMPARE(finishSpy.count(), 1);
        QCOMPARE(finishSpy.first().at(0).toBool(), false);
    }

    void testKeyringLoadAndSignOut() {
        installMockKeyring();

        QJsonObject creds;
        creds.insert(QStringLiteral("refresh_token"), QStringLiteral("rt_secret_123"));
        creds.insert(QStringLiteral("account_email"), QStringLiteral("user@example.com"));
        m_mockKeyring.insert(QStringLiteral("google_credentials"),
                             QString::fromUtf8(QJsonDocument(creds).toJson(QJsonDocument::Compact)));

        GoogleAuth::instance().reloadCredentials();
        QVERIFY(GoogleAuth::instance().isSignedIn());
        QCOMPARE(GoogleAuth::instance().accountEmail(), QStringLiteral("user@example.com"));
        QCOMPARE(countGoogleDbRows(), 0);

        GoogleAuth::instance().signOut();
        QVERIFY(!GoogleAuth::instance().isSignedIn());
        QVERIFY(GoogleAuth::instance().accountEmail().isEmpty());
        QVERIFY(!m_mockKeyring.contains(QStringLiteral("google_credentials")));
        QCOMPARE(countGoogleDbRows(), 0);
    }

    void testLegacySqliteMigrationPurgesDbAndMovesToKeyring() {
        installMockKeyring();

        const QString conn = QStringLiteral("tst_sync_legacy_conn");
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
            db.setDatabaseName(DatabaseManager::instance().databasePath());
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("INSERT OR REPLACE INTO sync_state (key, value) VALUES ('google_access_token', 'old_access')")));
            QVERIFY(q.exec(QStringLiteral("INSERT OR REPLACE INTO sync_state (key, value) VALUES ('google_token_expiry', '9999999999')")));
            QVERIFY(q.exec(QStringLiteral("INSERT OR REPLACE INTO sync_state (key, value) VALUES ('google_refresh_token', 'legacy_rt_456')")));
            QVERIFY(q.exec(QStringLiteral("INSERT OR REPLACE INTO sync_state (key, value) VALUES ('google_account_email', 'legacy@example.com')")));
            db.close();
        }
        QSqlDatabase::removeDatabase(conn);

        QCOMPARE(countGoogleDbRows(), 4);

        GoogleAuth::instance().reloadCredentials();

        // Signed in using migrated refresh token and email
        QVERIFY(GoogleAuth::instance().isSignedIn());
        QCOMPARE(GoogleAuth::instance().accountEmail(), QStringLiteral("legacy@example.com"));

        // All google_* rows (including access_token) purged from SQLite
        QCOMPARE(countGoogleDbRows(), 0);

        // Refresh token and email moved into keyring (and access_token is NOT stored in keyring)
        QVERIFY(m_mockKeyring.contains(QStringLiteral("google_credentials")));
        const QJsonObject stored = QJsonDocument::fromJson(
            m_mockKeyring.value(QStringLiteral("google_credentials")).toUtf8()).object();
        QCOMPARE(stored.value(QStringLiteral("refresh_token")).toString(), QStringLiteral("legacy_rt_456"));
        QCOMPARE(stored.value(QStringLiteral("account_email")).toString(), QStringLiteral("legacy@example.com"));
        QVERIFY(!stored.contains(QStringLiteral("access_token")));

        GoogleAuth::instance().signOut();
    }

    void testPkceAndStateGeneration() {
        // RFC 7636 Appendix B test vector
        QCOMPARE(GoogleAuth::computeCodeChallenge(QStringLiteral("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk")),
                 QStringLiteral("E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"));

        const QString v1 = GoogleAuth::generateCodeVerifier();
        const QString v2 = GoogleAuth::generateCodeVerifier();
        QVERIFY(v1.length() >= 43);
        QVERIFY(v1 != v2);
        QVERIFY(!v1.contains(QLatin1Char('+')) && !v1.contains(QLatin1Char('/')) && !v1.contains(QLatin1Char('=')));

        const QString s1 = GoogleAuth::generateOAuthState();
        const QString s2 = GoogleAuth::generateOAuthState();
        QVERIFY(s1.length() >= 32);
        QVERIFY(s1 != s2);
    }

    void cleanupTestCase() {
        SecretStore::setBackendForTesting(std::nullopt);
        m_tempDir.reset();
    }

private:
    std::unique_ptr<QTemporaryDir> m_tempDir;
};

QTEST_MAIN(TestSyncManager)
#include "tst_syncmanager.moc"
