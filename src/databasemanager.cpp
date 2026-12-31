#include "databasemanager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

#include "asyncsql/databaseconnection.h"

DatabaseManager &DatabaseManager::instance() {
  static DatabaseManager s_instance;
  return s_instance;
}

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

QString DatabaseManager::databasePath() const { return m_databasePath; }

int DatabaseManager::schemaVersion() const {
  if (m_databasePath.isEmpty()) {
    return 0;
  }

  int version = 0;
  const QString connName = QStringLiteral("schema_version_check_conn");
  {
    QSqlDatabase db =
        QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connName);
    db.setDatabaseName(m_databasePath);
    if (db.open()) {
      QSqlQuery q(db);
      if (q.exec(QStringLiteral("PRAGMA user_version;")) && q.next()) {
        version = q.value(0).toInt();
      }
      db.close();
    }
  }
  QSqlDatabase::removeDatabase(connName);
  return version;
}

QString DatabaseManager::resolveDatabasePath(const QString &customPath) const {
  if (!customPath.isEmpty()) {
    return customPath;
  }

  const QString defaultDir =
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

  return QDir(defaultDir).filePath(QStringLiteral("checkd.db"));
}

bool DatabaseManager::initialize(const QString &customPath) {
  m_databasePath = resolveDatabasePath(customPath);

  QFileInfo fileInfo(m_databasePath);
  QDir dir = fileInfo.dir();
  if (!dir.exists()) {
    if (!dir.mkpath(QStringLiteral("."))) {
      qWarning() << "Failed to create database directory:" << dir.path();
      return false;
    }
  }

  if (!initSchema(m_databasePath)) {
    qWarning() << "Failed to initialize database schema at:" << m_databasePath;
    return false;
  }

  // Configure AsyncSql connection defaults
  AsyncSql::DatabaseConnection::setDefaultDriver(
      AsyncSql::DatabaseConnection::SQLite);
  AsyncSql::DatabaseConnection::setDefaultDatabaseName(m_databasePath);
  AsyncSql::DatabaseConnection::setDefaultConnectOptions(
      QStringLiteral("QSQLITE_BUSY_TIMEOUT=5000"));

  qInfo() << "CheckD database successfully initialized at:" << m_databasePath;
  return true;
}

bool DatabaseManager::initSchema(const QString &path) {
  const QString connName = QStringLiteral("schema_init_connection");
  {
    QSqlDatabase db =
        QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connName);
    db.setDatabaseName(path);
    if (!db.open()) {
      qWarning() << "Cannot open database for schema initialization:"
                 << db.lastError().text();
      return false;
    }

    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("PRAGMA foreign_keys = ON;"))) {
      qWarning() << "Failed to enable foreign keys:" << q.lastError().text();
    }

    if (!q.exec(QStringLiteral("PRAGMA journal_mode = WAL;"))) {
      qWarning() << "Failed to enable WAL mode:" << q.lastError().text();
    }

    int currentVersion = 0;
    if (q.exec(QStringLiteral("PRAGMA user_version;")) && q.next()) {
      currentVersion = q.value(0).toInt();
    }

    if (!runMigrations(db, currentVersion)) {
      db.close();
      QSqlDatabase::removeDatabase(connName);
      return false;
    }

    db.close();
  }
  QSqlDatabase::removeDatabase(connName);
  return true;
}

bool DatabaseManager::runMigrations(QSqlDatabase &db, int currentVersion) {
  if (currentVersion >= kSchemaVersion) {
    return true;
  }

  if (currentVersion < 1) {
    if (!db.transaction()) {
      qWarning() << "Failed to start schema v1 transaction:"
                 << db.lastError().text();
      return false;
    }

    const QString schemaV1 = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS lists ("
        "    id         TEXT PRIMARY KEY,"
        "    name       TEXT NOT NULL,"
        "    color      TEXT NOT NULL,"
        "    position   INTEGER NOT NULL,"
        "    updated_at INTEGER NOT NULL DEFAULT 0"
        ");"
        "CREATE TABLE IF NOT EXISTS tasks ("
        "    id          TEXT PRIMARY KEY,"
        "    list_id     TEXT NOT NULL REFERENCES lists(id) ON DELETE CASCADE,"
        "    title       TEXT NOT NULL,"
        "    description TEXT NOT NULL DEFAULT '',"
        "    due_date    TEXT,"
        "    due_time    TEXT,"
        "    repeat_json TEXT,"
        "    position    INTEGER NOT NULL,"
        "    updated_at  INTEGER NOT NULL DEFAULT 0,"
        "    completed   INTEGER NOT NULL DEFAULT 0,"
        "    next_occurrence TEXT,"
        "    occurrence_index INTEGER NOT NULL DEFAULT 0,"
        "    notified_key TEXT"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_tasks_list_id ON tasks(list_id);"
        "CREATE TABLE IF NOT EXISTS sync_links ("
        "    entity_type TEXT    NOT NULL,"
        "    entity_id   TEXT    NOT NULL,"
        "    parent_id   TEXT,"
        "    remote_id   TEXT,"
        "    dirty       INTEGER NOT NULL DEFAULT 1,"
        "    deleted     INTEGER NOT NULL DEFAULT 0,"
        "    updated_at  INTEGER NOT NULL DEFAULT 0,"
        "    synced_at   INTEGER NOT NULL DEFAULT 0,"
        "    PRIMARY KEY (entity_type, entity_id)"
        ");"
        "CREATE TABLE IF NOT EXISTS sync_state ("
        "    key   TEXT PRIMARY KEY,"
        "    value TEXT NOT NULL"
        ");");

    QSqlQuery q(db);
    const QStringList statements =
        schemaV1.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &stmt : statements) {
      const QString trimmed = stmt.trimmed();
      if (!trimmed.isEmpty()) {
        if (!q.exec(trimmed)) {
          qWarning() << "Schema v1 execution failed:" << trimmed << ":"
                     << q.lastError().text();
          db.rollback();
          return false;
        }
      }
    }

    if (!q.exec(QStringLiteral("PRAGMA user_version = 1;"))) {
      qWarning() << "Failed to set user_version = 1:" << q.lastError().text();
      db.rollback();
      return false;
    }

    if (!db.commit()) {
      qWarning() << "Failed to commit schema v1 transaction:"
                 << db.lastError().text();
      return false;
    }
  }

  return true;
}
