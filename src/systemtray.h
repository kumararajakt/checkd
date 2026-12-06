#ifndef SYSTEMTRAY_H
#define SYSTEMTRAY_H

#include <QObject>
#include <QPointer>

class QQuickWindow;
class QQmlEngine;
#ifdef CHECKD_UI_KIRIGAMI
class KStatusNotifierItem;
#else
class QSystemTrayIcon;
class QMenu;
#endif
class QAction;

class SystemTray : public QObject
{
    Q_OBJECT

public:
    explicit SystemTray(QQuickWindow *window = nullptr, QObject *parent = nullptr);
    ~SystemTray() override;

    void setAssociatedWindow(QQuickWindow *window);
    void setQmlEngine(QQmlEngine *engine);

    Q_INVOKABLE void showNotification(const QString &title, const QString &message);
    Q_INVOKABLE void toggleWindow();
    Q_INVOKABLE void hideWindow();
    Q_INVOKABLE void showWindow();
    Q_INVOKABLE void trimMemory();

Q_SIGNALS:
    void openSettingsRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void onQuitRequested();

private:
    void setupTray();

    QPointer<QQuickWindow> m_window;
    QPointer<QQmlEngine> m_engine;
#ifdef CHECKD_UI_KIRIGAMI
    KStatusNotifierItem *m_trayItem = nullptr;
#else
    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayMenu = nullptr;
#endif
    QAction *m_toggleAction = nullptr;
    bool m_isQuitting = false;
};

#endif // SYSTEMTRAY_H
