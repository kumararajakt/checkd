#include "sidebarlistmodel.h"
#include "databasemanager.h"
#include "syncmanager.h"

#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlField>
#include <QSqlQuery>
#include <QTime>
#include <QTimer>
#include <QUuid>

#include "asyncsql/databaseexception.h"

using namespace AsyncSql;

SidebarListModel::SidebarListModel(QObject *parent)
    : AsyncSqlListModel(parent)
{
    setTable(QStringLiteral("lists"));
    setSelectQuery(QStringLiteral("SELECT * FROM lists ORDER BY position ASC"));

    connect(this, &AsyncSqlBaseModel::selected, this, &SidebarListModel::countChanged);
    connect(this, &AsyncSqlBaseModel::selected, this, &SidebarListModel::refreshOverdueCounts);
    connect(this, &QAbstractItemModel::modelReset, this, &SidebarListModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &SidebarListModel::refreshOverdueCounts);
    connect(this, &QAbstractItemModel::rowsInserted, this, &SidebarListModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &SidebarListModel::countChanged);
    connect(&DatabaseManager::instance(), &DatabaseManager::tasksChanged, this, &SidebarListModel::refreshOverdueCounts);
    connect(&SyncManager::instance(), &SyncManager::dataReloadRequested, this, &SidebarListModel::reload);

    auto *overdueTimer = new QTimer(this);
    overdueTimer->setInterval(60 * 1000);
    connect(overdueTimer, &QTimer::timeout, this, &SidebarListModel::refreshOverdueCounts);
    overdueTimer->start();

    select();
}

void SidebarListModel::onInit(QSqlDatabase &db)
{
    QSqlQuery q(db);
    q.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));
}

QHash<int, QByteArray> SidebarListModel::roleNames() const
{
    static const QHash<int, QByteArray> roles = {
        { IdRole, "id" },
        { NameRole, "name" },
        { LabelRole, "label" },
        { ColorRole, "color" },
        { ModelColorRole, "modelColor" },
        { PositionRole, "position" },
        { UpdatedAtRole, "updated_at" },
        { OverdueCountRole, "overdueCount" },
        { HasOverdueRole, "hasOverdue" }
    };
    return roles;
}

int SidebarListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return records_.count();
}

QVariant SidebarListModel::data(const QModelIndex &index, int role) const
{
    if (records_.isEmpty() || !index.isValid() || index.row() < 0 || index.row() >= records_.count()) {
        return QVariant();
    }

    const QSqlRecord &rec = records_.at(index.row());

    switch (role) {
    case IdRole:
        return rec.value(QStringLiteral("id"));
    case NameRole:
    case LabelRole:
    case Qt::DisplayRole:
    case Qt::EditRole:
        return rec.value(QStringLiteral("name"));
    case ColorRole:
    case ModelColorRole:
        return rec.value(QStringLiteral("color"));
    case PositionRole:
        return rec.value(QStringLiteral("position"));
    case UpdatedAtRole:
        return rec.value(QStringLiteral("updated_at"));
    case OverdueCountRole:
        return m_overdueCounts.value(rec.value(QStringLiteral("id")).toString(), 0);
    case HasOverdueRole:
        return m_overdueCounts.value(rec.value(QStringLiteral("id")).toString(), 0) > 0;
    default:
        return AsyncSqlListModel::data(index, role);
    }
}

bool SidebarListModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() < 0 || index.row() >= records_.count()) {
        return false;
    }

    if (role == NameRole || role == LabelRole || role == Qt::EditRole) {
        renameList(index.row(), value.toString());
        return true;
    } else if (role == ColorRole || role == ModelColorRole) {
        setListColor(index.row(), value.toString());
        return true;
    }

    return AsyncSqlListModel::setData(index, value, role);
}

QVariantMap SidebarListModel::get(int row) const
{
    if (row < 0 || row >= records_.count()) {
        return {};
    }

    const QSqlRecord &rec = records_.at(row);
    QVariantMap map;
    const QString id = rec.value(QStringLiteral("id")).toString();
    const int overdueCount = m_overdueCounts.value(id, 0);
    map.insert(QStringLiteral("id"), id);
    map.insert(QStringLiteral("name"), rec.value(QStringLiteral("name")));
    map.insert(QStringLiteral("label"), rec.value(QStringLiteral("name")));
    map.insert(QStringLiteral("color"), rec.value(QStringLiteral("color")));
    map.insert(QStringLiteral("modelColor"), rec.value(QStringLiteral("color")));
    map.insert(QStringLiteral("position"), rec.value(QStringLiteral("position")));
    map.insert(QStringLiteral("updated_at"), rec.value(QStringLiteral("updated_at")));
    map.insert(QStringLiteral("updatedAt"), rec.value(QStringLiteral("updated_at")));
    map.insert(QStringLiteral("overdueCount"), overdueCount);
    map.insert(QStringLiteral("hasOverdue"), overdueCount > 0);
    return map;
}

int SidebarListModel::indexOfId(const QString &id) const
{
    if (id.isEmpty()) {
        return -1;
    }

    for (int i = 0; i < records_.count(); ++i) {
        if (records_.at(i).value(QStringLiteral("id")).toString() == id) {
            return i;
        }
    }
    return -1;
}

bool SidebarListModel::setProperty(int row, const QString &property, const QVariant &value)
{
    if (row < 0 || row >= records_.count()) {
        return false;
    }

    if (property == QStringLiteral("name") || property == QStringLiteral("label")) {
        renameList(row, value.toString());
        return true;
    } else if (property == QStringLiteral("color") || property == QStringLiteral("modelColor")) {
        setListColor(row, value.toString());
        return true;
    }
    return false;
}

void SidebarListModel::addList(const QString &name, const QString &color)
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty()) {
        return;
    }

    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString colorVal = color.trimmed().isEmpty() ? QStringLiteral("#3b82f6") : color.trimmed();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    int maxPos = 0;
    for (const QSqlRecord &rec : std::as_const(records_)) {
        int pos = rec.value(QStringLiteral("position")).toInt();
        if (pos > maxPos) {
            maxPos = pos;
        }
    }
    const int newPos = maxPos + 1;

    QSqlRecord newRecord = emptyRecord_;
    if (newRecord.isEmpty()) {
        newRecord.append(QSqlField(QStringLiteral("id"), QMetaType(QMetaType::QString)));
        newRecord.append(QSqlField(QStringLiteral("name"), QMetaType(QMetaType::QString)));
        newRecord.append(QSqlField(QStringLiteral("color"), QMetaType(QMetaType::QString)));
        newRecord.append(QSqlField(QStringLiteral("position"), QMetaType(QMetaType::Int)));
        newRecord.append(QSqlField(QStringLiteral("updated_at"), QMetaType(QMetaType::LongLong)));
    }
    newRecord.setValue(QStringLiteral("id"), id);
    newRecord.setValue(QStringLiteral("name"), trimmedName);
    newRecord.setValue(QStringLiteral("color"), colorVal);
    newRecord.setValue(QStringLiteral("position"), newPos);
    newRecord.setValue(QStringLiteral("updated_at"), now);

    const int newRow = records_.count();
    beginInsertRows(QModelIndex(), newRow, newRow);
    records_.append(newRecord);
    originalRecords_.append(newRecord);
    endInsertRows();

    QueryRequest request(this, QString(), tableName_, QueryRequest::CustomOperation);
    request.setCustomOperation([id, trimmedName, colorVal, newPos, now](QSqlDatabase db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "INSERT INTO lists (id, name, color, position, updated_at) "
            "VALUES (?, ?, ?, ?, ?)"
        ));
        q.addBindValue(id);
        q.addBindValue(trimmedName);
        q.addBindValue(colorVal);
        q.addBindValue(newPos);
        q.addBindValue(now);
        if (!q.exec()) {
            qWarning() << "Failed to insert list:" << q.lastError().text();
            throw DatabaseException(q.lastError());
        }

        QSqlQuery sq(db);
        sq.prepare(QStringLiteral(
            "INSERT INTO sync_links (entity_type, entity_id, parent_id, dirty, deleted, updated_at) "
            "VALUES ('list', ?, NULL, 1, 0, ?) "
            "ON CONFLICT(entity_type, entity_id) DO UPDATE SET "
            "dirty = 1, deleted = 0, updated_at = excluded.updated_at"
        ));
        sq.addBindValue(id);
        sq.addBindValue(now);
        if (!sq.exec()) {
            qWarning() << "Failed to insert sync_link for list:" << sq.lastError().text();
            throw DatabaseException(sq.lastError());
        }
    });

    Q_EMIT execute(request);
}

void SidebarListModel::renameList(int row, const QString &name)
{
    const QString trimmedName = name.trimmed();
    if (trimmedName.isEmpty() || row < 0 || row >= records_.count()) {
        return;
    }

    const QString id = records_.at(row).value(QStringLiteral("id")).toString();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    QSqlRecord rec = records_.at(row);
    rec.setValue(QStringLiteral("name"), trimmedName);
    rec.setValue(QStringLiteral("updated_at"), now);
    records_[row] = rec;
    originalRecords_ = records_;

    const QModelIndex idx = index(row, 0);
    Q_EMIT dataChanged(idx, idx, { NameRole, LabelRole, UpdatedAtRole });

    QueryRequest request(this, QString(), tableName_, QueryRequest::CustomOperation);
    request.setCustomOperation([id, trimmedName, now](QSqlDatabase db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE lists SET name = ?, updated_at = ? WHERE id = ?"));
        q.addBindValue(trimmedName);
        q.addBindValue(now);
        q.addBindValue(id);
        if (!q.exec()) {
            throw DatabaseException(q.lastError());
        }

        QSqlQuery sq(db);
        sq.prepare(QStringLiteral(
            "INSERT INTO sync_links (entity_type, entity_id, parent_id, dirty, deleted, updated_at) "
            "VALUES ('list', ?, NULL, 1, 0, ?) "
            "ON CONFLICT(entity_type, entity_id) DO UPDATE SET "
            "dirty = 1, deleted = 0, updated_at = excluded.updated_at"
        ));
        sq.addBindValue(id);
        sq.addBindValue(now);
        if (!sq.exec()) {
            throw DatabaseException(sq.lastError());
        }
    });

    Q_EMIT execute(request);
}

void SidebarListModel::setListColor(int row, const QString &color)
{
    const QString trimmedColor = color.trimmed();
    if (trimmedColor.isEmpty() || row < 0 || row >= records_.count()) {
        return;
    }

    const QString id = records_.at(row).value(QStringLiteral("id")).toString();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    QSqlRecord rec = records_.at(row);
    rec.setValue(QStringLiteral("color"), trimmedColor);
    rec.setValue(QStringLiteral("updated_at"), now);
    records_[row] = rec;
    originalRecords_ = records_;

    const QModelIndex idx = index(row, 0);
    Q_EMIT dataChanged(idx, idx, { ColorRole, ModelColorRole, UpdatedAtRole });

    QueryRequest request(this, QString(), tableName_, QueryRequest::CustomOperation);
    request.setCustomOperation([id, trimmedColor, now](QSqlDatabase db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE lists SET color = ?, updated_at = ? WHERE id = ?"));
        q.addBindValue(trimmedColor);
        q.addBindValue(now);
        q.addBindValue(id);
        if (!q.exec()) {
            throw DatabaseException(q.lastError());
        }

        QSqlQuery sq(db);
        sq.prepare(QStringLiteral(
            "INSERT INTO sync_links (entity_type, entity_id, parent_id, dirty, deleted, updated_at) "
            "VALUES ('list', ?, NULL, 1, 0, ?) "
            "ON CONFLICT(entity_type, entity_id) DO UPDATE SET "
            "dirty = 1, deleted = 0, updated_at = excluded.updated_at"
        ));
        sq.addBindValue(id);
        sq.addBindValue(now);
        if (!sq.exec()) {
            throw DatabaseException(sq.lastError());
        }
    });

    Q_EMIT execute(request);
}

bool SidebarListModel::remove(int row)
{
    if (row < 0 || row >= records_.count()) {
        return false;
    }

    const QString id = records_.at(row).value(QStringLiteral("id")).toString();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    beginRemoveRows(QModelIndex(), row, row);
    records_.removeAt(row);
    originalRecords_ = records_;
    endRemoveRows();

    QueryRequest request(this, QString(), tableName_, QueryRequest::CustomOperation);
    request.setCustomOperation([id, now](QSqlDatabase db) {
        QSqlQuery tq(db);
        tq.prepare(QStringLiteral("SELECT id FROM tasks WHERE list_id = ?"));
        tq.addBindValue(id);
        QStringList taskIds;
        if (tq.exec()) {
            while (tq.next()) {
                taskIds << tq.value(0).toString();
            }
        }

        QSqlQuery q(db);
        q.prepare(QStringLiteral("DELETE FROM lists WHERE id = ?"));
        q.addBindValue(id);
        if (!q.exec()) {
            throw DatabaseException(q.lastError());
        }

        QSqlQuery sq(db);
        sq.prepare(QStringLiteral(
            "INSERT INTO sync_links (entity_type, entity_id, parent_id, dirty, deleted, updated_at) "
            "VALUES ('list', ?, NULL, 1, 1, ?) "
            "ON CONFLICT(entity_type, entity_id) DO UPDATE SET "
            "dirty = 1, deleted = 1, updated_at = excluded.updated_at"
        ));
        sq.addBindValue(id);
        sq.addBindValue(now);
        if (!sq.exec()) {
            throw DatabaseException(sq.lastError());
        }

        for (const QString &taskId : taskIds) {
            QSqlQuery stq(db);
            stq.prepare(QStringLiteral(
                "INSERT INTO sync_links (entity_type, entity_id, parent_id, dirty, deleted, updated_at) "
                "VALUES ('task', ?, ?, 1, 1, ?) "
                "ON CONFLICT(entity_type, entity_id) DO UPDATE SET "
                "parent_id = COALESCE(excluded.parent_id, sync_links.parent_id), "
                "dirty = 1, deleted = 1, updated_at = excluded.updated_at"
            ));
            stq.addBindValue(taskId);
            stq.addBindValue(id);
            stq.addBindValue(now);
            stq.exec();
        }
    });

    Q_EMIT execute(request);
    return true;
}

void SidebarListModel::deleteList(int row)
{
    remove(row);
}

void SidebarListModel::move(int from, int to)
{
    if (from < 0 || from >= records_.count() || to < 0 || to >= records_.count() || from == to) {
        return;
    }

    const int destIndex = (to > from) ? to + 1 : to;
    if (!beginMoveRows(QModelIndex(), from, from, QModelIndex(), destIndex)) {
        return;
    }

    records_.move(from, to);
    endMoveRows();

    QList<QPair<QString, int>> updates;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (int i = 0; i < records_.count(); ++i) {
        QSqlRecord rec = records_.at(i);
        const int pos = i + 1;
        rec.setValue(QStringLiteral("position"), pos);
        rec.setValue(QStringLiteral("updated_at"), now);
        records_[i] = rec;
        updates.append({ rec.value(QStringLiteral("id")).toString(), pos });
    }
    originalRecords_ = records_;

    QueryRequest request(this, QString(), tableName_, QueryRequest::CustomOperation);
    request.setCustomOperation([updates, now](QSqlDatabase db) {
        for (const auto &item : updates) {
            QSqlQuery q(db);
            q.prepare(QStringLiteral("UPDATE lists SET position = ?, updated_at = ? WHERE id = ?"));
            q.addBindValue(item.second);
            q.addBindValue(now);
            q.addBindValue(item.first);
            q.exec();

            QSqlQuery sq(db);
            sq.prepare(QStringLiteral(
                "INSERT INTO sync_links (entity_type, entity_id, parent_id, dirty, deleted, updated_at) "
                "VALUES ('list', ?, NULL, 1, 0, ?) "
                "ON CONFLICT(entity_type, entity_id) DO UPDATE SET "
                "dirty = 1, deleted = 0, updated_at = excluded.updated_at"
            ));
            sq.addBindValue(item.first);
            sq.addBindValue(now);
            sq.exec();
        }
    });

    Q_EMIT execute(request);
}

namespace {
bool isDateTimeOverdue(const QDate &date, const QString &timeStr, const QDateTime &now)
{
    if (!date.isValid()) {
        return false;
    }
    if (timeStr.trimmed().isEmpty()) {
        return date < now.date();
    }
    QTime time = QTime::fromString(timeStr.trimmed(), QStringLiteral("hh:mm"));
    if (!time.isValid()) {
        time = QTime::fromString(timeStr.trimmed(), QStringLiteral("h:mm"));
    }
    if (!time.isValid()) {
        return date < now.date();
    }
    return QDateTime(date, time) < now;
}

bool isTaskOverdue(const QString &dueDateStr,
                   const QString &dueTimeStr,
                   const QString &repeatJson,
                   const QString &nextOccurrence,
                   const QDateTime &now)
{
    if (!repeatJson.trimmed().isEmpty()) {
        const QJsonDocument doc = QJsonDocument::fromJson(repeatJson.toUtf8());
        if (doc.isObject()) {
            const QJsonObject obj = doc.object();
            const QString type = obj.value(QStringLiteral("type")).toString();
            if (!type.isEmpty()) {
                QString dateStr = nextOccurrence.trimmed();
                if (dateStr.isEmpty()) {
                    dateStr = obj.value(QStringLiteral("startDate")).toString().trimmed();
                }
                if (dateStr.isEmpty()) {
                    dateStr = dueDateStr.trimmed();
                }

                QDate occDate = QDate::fromString(dateStr, QStringLiteral("yyyy-MM-dd"));
                if (!occDate.isValid()) {
                    return false;
                }

                if (nextOccurrence.trimmed().isEmpty() && type == QStringLiteral("week")) {
                    const QJsonArray days = obj.value(QStringLiteral("days")).toArray();
                    if (!days.isEmpty()) {
                        for (int offset = 0; offset < 7; ++offset) {
                            const QDate candidate = occDate.addDays(offset);
                            const int jsDay = candidate.dayOfWeek() % 7;
                            bool match = false;
                            for (const QJsonValue &v : days) {
                                if (v.toInt(-1) == jsDay) {
                                    match = true;
                                    break;
                                }
                            }
                            if (match) {
                                occDate = candidate;
                                break;
                            }
                        }
                    }
                }

                QString timeStr = obj.value(QStringLiteral("time")).toString().trimmed();
                if (timeStr.isEmpty()) {
                    timeStr = dueTimeStr.trimmed();
                }
                return isDateTimeOverdue(occDate, timeStr, now);
            }
        }
    }

    if (dueDateStr.trimmed().isEmpty()) {
        return false;
    }
    const QDate dueDate = QDate::fromString(dueDateStr.trimmed(), QStringLiteral("yyyy-MM-dd"));
    return isDateTimeOverdue(dueDate, dueTimeStr, now);
}
} // namespace

void SidebarListModel::reload()
{
    select();
}

void SidebarListModel::refreshOverdueCounts()
{
    const QString dbPath = DatabaseManager::instance().databasePath();
    if (dbPath.isEmpty()) {
        return;
    }

    QHash<QString, int> newCounts;
    const QString connName = QStringLiteral("checkd_sidebar_overdue_%1").arg(reinterpret_cast<quintptr>(this));
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connName);
        db.setDatabaseName(dbPath);
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec(QStringLiteral(
                    "SELECT list_id, due_date, due_time, repeat_json, next_occurrence "
                    "FROM tasks WHERE completed = 0"))) {
                const QDateTime now = QDateTime::currentDateTime();
                while (q.next()) {
                    const QString listId = q.value(0).toString();
                    const QString dueDate = q.value(1).toString();
                    const QString dueTime = q.value(2).toString();
                    const QString repeatJson = q.value(3).toString();
                    const QString nextOcc = q.value(4).toString();
                    if (isTaskOverdue(dueDate, dueTime, repeatJson, nextOcc, now)) {
                        newCounts[listId] = newCounts.value(listId, 0) + 1;
                    }
                }
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(connName);

    if (newCounts != m_overdueCounts) {
        m_overdueCounts = newCounts;
        if (!records_.isEmpty()) {
            Q_EMIT dataChanged(index(0, 0), index(records_.count() - 1, 0), { OverdueCountRole, HasOverdueRole });
        }
    }
}

bool SidebarListModel::getResults(const AsyncSql::QueryResult &result)
{
    const bool ok = AsyncSqlListModel::getResults(result);
    if (ok) {
        Q_EMIT countChanged();
        refreshOverdueCounts();
    }
    return ok;
}
