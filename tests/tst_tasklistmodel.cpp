#include <QTest>
#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "databasemanager.h"
#include "sidebarlistmodel.h"
#include "tasklistmodel.h"
#include "taskfilterproxymodel.h"

class TestTaskListModel : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();

    void testInitialEmpty();
    void testAddTask();
    void testSetCompleted();
    void testUpdateDetails();
    void testGetMethod();
    void testDeleteTask();
    void testTaskFilterProxyModel();
    void testCompleteRepeatingTaskAdvancesOccurrence();
    void testIsOverdueRoleAndSchemaVersion();
    void testMoveToList();

private:
    QTemporaryDir m_tempDir;
    QString m_dbPath;
    QString m_listId;
};

void TestTaskListModel::initTestCase()
{
    QVERIFY(m_tempDir.isValid());
    m_dbPath = m_tempDir.filePath(QStringLiteral("test_checkd_tasks.db"));

    QVERIFY(DatabaseManager::instance().initialize(m_dbPath));
    QCOMPARE(DatabaseManager::instance().databasePath(), m_dbPath);

    // Create a list to associate tasks with
    SidebarListModel listModel;
    QSignalSpy listSpy(&listModel, &AsyncSql::AsyncSqlBaseModel::selected);
    QVERIFY(listSpy.wait(3000));

    listModel.addList(QStringLiteral("Task Test List"), QStringLiteral("#3b82f6"));
    QTest::qWait(100);

    QVariantMap list = listModel.get(0);
    m_listId = list.value(QStringLiteral("id")).toString();
    QVERIFY(!m_listId.isEmpty());
}

void TestTaskListModel::cleanupTestCase()
{
    QTest::qWait(200);
}

void TestTaskListModel::testInitialEmpty()
{
    TaskListModel model;
    QCOMPARE(model.rowCount(), 0);

    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.property("count").toInt(), 0);
}

void TestTaskListModel::testAddTask()
{
    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    QSignalSpy countSpy(&model, &TaskListModel::countChanged);
    model.addTask(QStringLiteral("First Task"), QStringLiteral("My description"), QStringLiteral("2026-11-01"), QStringLiteral("09:00"));

    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(countSpy.count(), 1);

    QModelIndex idx = model.index(0, 0);
    QCOMPARE(model.data(idx, TaskListModel::TitleRole).toString(), QStringLiteral("First Task"));
    QCOMPARE(model.data(idx, TaskListModel::DescriptionRole).toString(), QStringLiteral("My description"));
    QCOMPARE(model.data(idx, TaskListModel::DueDateRole).toString(), QStringLiteral("2026-11-01"));
    QCOMPARE(model.data(idx, TaskListModel::DueTimeRole).toString(), QStringLiteral("09:00"));
    QCOMPARE(model.data(idx, TaskListModel::IsCompletedRole).toBool(), false);
    QVERIFY(!model.data(idx, TaskListModel::IdRole).toString().isEmpty());

    QTest::qWait(100);

    // Verify persistence with a fresh model
    TaskListModel model2;
    QSignalSpy selectSpy2(&model2, &AsyncSql::AsyncSqlBaseModel::selected);
    model2.setListId(m_listId);
    QVERIFY(selectSpy2.wait(3000));
    QCOMPARE(model2.rowCount(), 1);
    QModelIndex idx2 = model2.index(0, 0);
    QCOMPARE(model2.data(idx2, TaskListModel::TitleRole).toString(), QStringLiteral("First Task"));
    QCOMPARE(model2.data(idx2, TaskListModel::DescriptionRole).toString(), QStringLiteral("My description"));
}

void TestTaskListModel::testSetCompleted()
{
    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));
    QCOMPARE(model.rowCount(), 1);

    // Toggle completed via setProperty
    QVERIFY(model.setProperty(0, QStringLiteral("isCompleted"), true));
    QModelIndex idx = model.index(0, 0);
    QCOMPARE(model.data(idx, TaskListModel::IsCompletedRole).toBool(), true);

    QTest::qWait(100);

    TaskListModel model2;
    QSignalSpy selectSpy2(&model2, &AsyncSql::AsyncSqlBaseModel::selected);
    model2.setListId(m_listId);
    QVERIFY(selectSpy2.wait(3000));
    QCOMPARE(model2.data(model2.index(0, 0), TaskListModel::IsCompletedRole).toBool(), true);
}

void TestTaskListModel::testUpdateDetails()
{
    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    // Update title, description, due date, due time
    QVERIFY(model.setProperty(0, QStringLiteral("title"), QStringLiteral("Updated Task Title")));
    QVERIFY(model.setProperty(0, QStringLiteral("description"), QStringLiteral("Updated Desc")));
    QVERIFY(model.setProperty(0, QStringLiteral("dueDate"), QStringLiteral("2026-12-25")));
    QVERIFY(model.setProperty(0, QStringLiteral("dueTime"), QStringLiteral("18:30")));

    QModelIndex idx = model.index(0, 0);
    QCOMPARE(model.data(idx, TaskListModel::TitleRole).toString(), QStringLiteral("Updated Task Title"));
    QCOMPARE(model.data(idx, TaskListModel::DescriptionRole).toString(), QStringLiteral("Updated Desc"));
    QCOMPARE(model.data(idx, TaskListModel::DueDateRole).toString(), QStringLiteral("2026-12-25"));
    QCOMPARE(model.data(idx, TaskListModel::DueTimeRole).toString(), QStringLiteral("18:30"));

    QTest::qWait(100);

    TaskListModel model2;
    QSignalSpy selectSpy2(&model2, &AsyncSql::AsyncSqlBaseModel::selected);
    model2.setListId(m_listId);
    QVERIFY(selectSpy2.wait(3000));
    QModelIndex idx2 = model2.index(0, 0);
    QCOMPARE(model2.data(idx2, TaskListModel::TitleRole).toString(), QStringLiteral("Updated Task Title"));
    QCOMPARE(model2.data(idx2, TaskListModel::DueDateRole).toString(), QStringLiteral("2026-12-25"));
}

void TestTaskListModel::testGetMethod()
{
    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    QVariantMap task = model.get(0);
    QCOMPARE(task.value(QStringLiteral("title")).toString(), QStringLiteral("Updated Task Title"));
    QCOMPARE(task.value(QStringLiteral("description")).toString(), QStringLiteral("Updated Desc"));
    QCOMPARE(task.value(QStringLiteral("dueDate")).toString(), QStringLiteral("2026-12-25"));
    QCOMPARE(task.value(QStringLiteral("dueTime")).toString(), QStringLiteral("18:30"));
    QCOMPARE(task.value(QStringLiteral("isCompleted")).toBool(), true);
    QCOMPARE(task.value(QStringLiteral("listId")).toString(), m_listId);
    QVERIFY(!task.value(QStringLiteral("id")).toString().isEmpty());
}

void TestTaskListModel::testDeleteTask()
{
    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));
    QCOMPARE(model.rowCount(), 1);

    QSignalSpy countSpy(&model, &TaskListModel::countChanged);
    QVERIFY(model.remove(0));
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(countSpy.count(), 1);

    QTest::qWait(100);

    TaskListModel model2;
    QSignalSpy selectSpy2(&model2, &AsyncSql::AsyncSqlBaseModel::selected);
    model2.setListId(m_listId);
    QVERIFY(selectSpy2.wait(3000));
    QCOMPARE(model2.rowCount(), 0);
}

void TestTaskListModel::testTaskFilterProxyModel()
{
    TaskListModel taskModel;
    QSignalSpy selectSpy(&taskModel, &AsyncSql::AsyncSqlBaseModel::selected);
    taskModel.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    taskModel.addTask(QStringLiteral("Active Task 1"));
    taskModel.addTask(QStringLiteral("Task to complete"));

    QCOMPARE(taskModel.rowCount(), 2);

    TaskFilterProxyModel activeProxy;
    activeProxy.setSourceTaskListModel(&taskModel);
    activeProxy.setFilterCompleted(false);

    TaskFilterProxyModel completedProxy;
    completedProxy.setSourceTaskListModel(&taskModel);
    completedProxy.setFilterCompleted(true);

    QCOMPARE(activeProxy.rowCount(), 2);
    QCOMPARE(completedProxy.rowCount(), 0);

    // Complete the second task
    activeProxy.setCompleted(1, true);

    QCOMPARE(activeProxy.rowCount(), 1);
    QCOMPARE(completedProxy.rowCount(), 1);
    QCOMPARE(activeProxy.data(activeProxy.index(0, 0), TaskListModel::TitleRole).toString(), QStringLiteral("Active Task 1"));
    QCOMPARE(completedProxy.data(completedProxy.index(0, 0), TaskListModel::TitleRole).toString(), QStringLiteral("Task to complete"));

    // Uncomplete from completed proxy
    completedProxy.setCompleted(0, false);
    QCOMPARE(activeProxy.rowCount(), 2);
    QCOMPARE(completedProxy.rowCount(), 0);

    // Clean up
    taskModel.remove(0);
    taskModel.remove(0);
}

void TestTaskListModel::testCompleteRepeatingTaskAdvancesOccurrence()
{
    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    const QString repeatCfg = QStringLiteral("{\"type\":\"day\",\"interval\":2,\"startDate\":\"2026-10-20\"}");
    model.addTask(QStringLiteral("Recurring Task"), QString(), QStringLiteral("2026-10-20"), QStringLiteral("09:00"), repeatCfg);
    QCOMPARE(model.rowCount(), 1);
    QTest::qWait(100);

    // Completing a repeating task via TaskListModel must advance occurrence and stay incomplete
    model.setCompleted(0, true);

    const QModelIndex idx = model.index(0, 0);
    QCOMPARE(model.data(idx, TaskListModel::IsCompletedRole).toBool(), false);
    QCOMPARE(model.data(idx, TaskListModel::DueDateRole).toString(), QStringLiteral("2026-10-22"));
    QCOMPARE(model.data(idx, TaskListModel::NextOccurrenceRole).toString(), QStringLiteral("2026-10-22"));
    QCOMPARE(model.data(idx, TaskListModel::OccurrenceIndexRole).toLongLong(), 1);

    const QJsonObject updatedObj = QJsonDocument::fromJson(
        model.data(idx, TaskListModel::RepeatJsonRole).toString().toUtf8()).object();
    QCOMPARE(updatedObj.value(QStringLiteral("startDate")).toString(), QStringLiteral("2026-10-22"));

    QTest::qWait(100);

    // Verify persisted state in SQLite
    TaskListModel model2;
    QSignalSpy selectSpy2(&model2, &AsyncSql::AsyncSqlBaseModel::selected);
    model2.setListId(m_listId);
    QVERIFY(selectSpy2.wait(3000));
    QCOMPARE(model2.rowCount(), 1);
    const QModelIndex idx2 = model2.index(0, 0);
    QCOMPARE(model2.data(idx2, TaskListModel::IsCompletedRole).toBool(), false);
    QCOMPARE(model2.data(idx2, TaskListModel::DueDateRole).toString(), QStringLiteral("2026-10-22"));
    QCOMPARE(model2.data(idx2, TaskListModel::OccurrenceIndexRole).toLongLong(), 1);

    model.remove(0);
    QTest::qWait(100);
}

void TestTaskListModel::testIsOverdueRoleAndSchemaVersion()
{
    QCOMPARE(DatabaseManager::instance().schemaVersion(), DatabaseManager::kSchemaVersion);

    TaskListModel model;
    QSignalSpy selectSpy(&model, &AsyncSql::AsyncSqlBaseModel::selected);
    model.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    const QString yesterday = QDate::currentDate().addDays(-1).toString(QStringLiteral("yyyy-MM-dd"));
    const QString tomorrow = QDate::currentDate().addDays(1).toString(QStringLiteral("yyyy-MM-dd"));

    model.addTask(QStringLiteral("Past Due"), QString(), yesterday);
    model.addTask(QStringLiteral("Future Due"), QString(), tomorrow);
    const QString pastRepeat = QStringLiteral("{\"type\":\"day\",\"interval\":1,\"startDate\":\"%1\"}").arg(yesterday);
    model.addTask(QStringLiteral("Past Repeat"), QString(), QString(), QString(), pastRepeat);

    QCOMPARE(model.data(model.index(0, 0), TaskListModel::IsOverdueRole).toBool(), true);
    QCOMPARE(model.data(model.index(1, 0), TaskListModel::IsOverdueRole).toBool(), false);
    QCOMPARE(model.data(model.index(2, 0), TaskListModel::IsOverdueRole).toBool(), true);
    QCOMPARE(model.get(0).value(QStringLiteral("isOverdue")).toBool(), true);

    // Completing the past-due task clears overdue
    model.setCompleted(0, true);
    QCOMPARE(model.data(model.index(0, 0), TaskListModel::IsOverdueRole).toBool(), false);

    // Verify SidebarListModel async overdue count reflects the remaining overdue repeating task
    QTest::qWait(100);
    SidebarListModel listModel;
    QSignalSpy listSpy(&listModel, &AsyncSql::AsyncSqlBaseModel::selected);
    QVERIFY(listSpy.wait(3000));
    QTest::qWait(150);
    QCOMPARE(listModel.data(listModel.index(0, 0), SidebarListModel::OverdueCountRole).toInt(), 1);
    QCOMPARE(listModel.data(listModel.index(0, 0), SidebarListModel::HasOverdueRole).toBool(), true);

    // Clean up
    model.remove(2);
    model.remove(1);
    model.remove(0);
    QTest::qWait(100);
}

void TestTaskListModel::testMoveToList()
{
    // Create a second list
    SidebarListModel listModel;
    QSignalSpy listSpy(&listModel, &AsyncSql::AsyncSqlBaseModel::selected);
    QVERIFY(listSpy.wait(3000));
    listModel.addList(QStringLiteral("Target List"), QStringLiteral("#10b981"));
    QTest::qWait(100);

    QCOMPARE(listModel.rowCount(), 2);
    QVariantMap secondList = listModel.get(1);
    const QString secondListId = secondList.value(QStringLiteral("id")).toString();
    QVERIFY(!secondListId.isEmpty());

    TaskListModel taskModel;
    QSignalSpy selectSpy(&taskModel, &AsyncSql::AsyncSqlBaseModel::selected);
    taskModel.setListId(m_listId);
    QVERIFY(selectSpy.wait(3000));

    // Check otherLists()
    QVariantList others = taskModel.otherLists();
    QCOMPARE(others.count(), 1);
    QCOMPARE(others.first().toMap().value(QStringLiteral("id")).toString(), secondListId);

    // Add a task to the first list and simulate it already having a synced remote_id
    taskModel.addTask(QStringLiteral("Task To Move"));
    QCOMPARE(taskModel.rowCount(), 1);
    const QString movedTaskId = taskModel.data(taskModel.index(0, 0), TaskListModel::IdRole).toString();
    QTest::qWait(100);

    const QString syncConn = QStringLiteral("tst_move_sync_conn");
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), syncConn);
        db.setDatabaseName(m_dbPath);
        QVERIFY(db.open());
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE sync_links SET remote_id = 'remote_evt_1', dirty = 0 WHERE entity_type = 'task' AND entity_id = ?"));
        q.addBindValue(movedTaskId);
        QVERIFY(q.exec());
        db.close();
    }
    QSqlDatabase::removeDatabase(syncConn);

    // Move task to second list
    QVERIFY(taskModel.moveToList(0, secondListId));
    QCOMPARE(taskModel.rowCount(), 0);

    QTest::qWait(100);

    // Verify sync_links created a delete tombstone for the old calendar and cleared remote_id on moved task
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), syncConn);
        db.setDatabaseName(m_dbPath);
        QVERIFY(db.open());

        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT parent_id, remote_id, dirty, deleted FROM sync_links WHERE entity_type = 'task' AND entity_id = ?"));
        q.addBindValue(movedTaskId);
        QVERIFY(q.exec() && q.next());
        QCOMPARE(q.value(0).toString(), secondListId);
        QVERIFY(q.value(1).isNull() || q.value(1).toString().isEmpty());
        QCOMPARE(q.value(2).toInt(), 1);
        QCOMPARE(q.value(3).toInt(), 0);

        QSqlQuery tq(db);
        tq.prepare(QStringLiteral("SELECT parent_id, remote_id, dirty, deleted FROM sync_links WHERE entity_type = 'task' AND entity_id = ?"));
        tq.addBindValue(QStringLiteral("moved:%1:remote_evt_1").arg(movedTaskId));
        QVERIFY(tq.exec() && tq.next());
        QCOMPARE(tq.value(0).toString(), m_listId);
        QCOMPARE(tq.value(1).toString(), QStringLiteral("remote_evt_1"));
        QCOMPARE(tq.value(2).toInt(), 1);
        QCOMPARE(tq.value(3).toInt(), 1);

        db.close();
    }
    QSqlDatabase::removeDatabase(syncConn);

    // Verify task is now in second list
    TaskListModel targetTaskModel;
    QSignalSpy targetSpy(&targetTaskModel, &AsyncSql::AsyncSqlBaseModel::selected);
    targetTaskModel.setListId(secondListId);
    QVERIFY(targetSpy.wait(3000));

    QCOMPARE(targetTaskModel.rowCount(), 1);
    QCOMPARE(targetTaskModel.data(targetTaskModel.index(0, 0), TaskListModel::TitleRole).toString(),
             QStringLiteral("Task To Move"));

    // Clean up
    targetTaskModel.remove(0);
    listModel.deleteList(1);
}

QTEST_MAIN(TestTaskListModel)
#include "tst_tasklistmodel.moc"
