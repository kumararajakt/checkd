#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QString>

class QSqlDatabase;

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static constexpr int kSchemaVersion = 1;

    static DatabaseManager &instance();

    bool initialize(const QString &customPath = QString());
    QString databasePath() const;
    int schemaVersion() const;

Q_SIGNALS:
    void tasksChanged();
    void localDataChanged();

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override = default;

    QString resolveDatabasePath(const QString &customPath) const;
    bool initSchema(const QString &path);
    bool runMigrations(QSqlDatabase &db, int currentVersion);

    QString m_databasePath;
};

#endif // DATABASEMANAGER_H
