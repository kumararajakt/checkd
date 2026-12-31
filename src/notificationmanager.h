#ifndef NOTIFICATIONMANAGER_H
#define NOTIFICATIONMANAGER_H

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QDate>
#ifndef CHECKD_UI_KIRIGAMI
#include <QHash>
#endif

class QWindow;

class NotificationManager : public QObject
{
    Q_OBJECT

public:
    static NotificationManager &instance();

    explicit NotificationManager(QObject *parent = nullptr);
    ~NotificationManager() override;

    void setAssociatedWindow(QWindow *window);
    QWindow *associatedWindow() const;

    Q_INVOKABLE void resetNotifications();
    Q_INVOKABLE void checkNotifications();
    Q_INVOKABLE void markTaskCompleted(const QString &taskId);

    static QDate resolveCurrentOccurrenceDate(const QString &repeatJson,
                                              const QString &nextOccurrence,
                                              const QString &dueDate = QString());
    static QString computeNextOccurrence(const QString &repeatJson, const QDate &fromDate);

Q_SIGNALS:
    void taskStateChanged();
    void notificationRequested(const QString &title, const QString &message);

private Q_SLOTS:
    void onCheckTimer();
#ifndef CHECKD_UI_KIRIGAMI
    void onDBusActionInvoked(quint32 id, const QString &actionKey);
    void onDBusNotificationClosed(quint32 id, quint32 reason);
#endif

private:
    void sendNotification(const QString &taskId, const QString &listId,
                          const QString &title, const QString &body,
                          const QString &notifiedKey, bool isRepeating,
                          const QString &repeatJson, const QString &nextOcc);

    void updateNotifiedKey(const QString &taskId, const QString &notifiedKey, qint64 nowMs);
    void updateNextOccurrence(const QString &taskId, const QString &nextOcc, qint64 nowMs);
    void ensureNotifyRcExists();

    QPointer<QWindow> m_window;
    QTimer m_timer;
#ifndef CHECKD_UI_KIRIGAMI
    QHash<quint32, QString> m_pendingNotifTaskIds;
#endif
};

#endif // NOTIFICATIONMANAGER_H
