#include <QApplication>
#include <QQmlApplicationEngine>
#include <QtQml>
#include <QUrl>
#include <QQuickStyle>
#include <KLocalizedContext>
#include <KLocalizedString>
#include <KIconTheme>

#include <QQuickWindow>
#include "appsettings.h"
#include "databasemanager.h"
#include "notificationmanager.h"
#include "syncmanager.h"
#include "systemtray.h"

int main(int argc, char *argv[])
{
#if defined(Q_OS_LINUX)
    if (!qEnvironmentVariableIsSet("MALLOC_ARENA_MAX")) {
        qputenv("MALLOC_ARENA_MAX", "2");
    }
#endif
    qSetMessagePattern(QStringLiteral("%{time hh:mm:ss.zzz} [%{type}] %{message}"));
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("checkd"));
    KIconTheme::initTheme();
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("checkd"));
    QApplication::setDesktopFileName(QStringLiteral("com.kumar.checkd"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("com.kumar.checkd"), QIcon::fromTheme(QStringLiteral("checkd"))));
    app.setQuitOnLastWindowClosed(false);

    DatabaseManager::instance().initialize();

    QApplication::setStyle(QStringLiteral("breeze"));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QQmlApplicationEngine engine;

    SystemTray systemTray(nullptr, &app);
    systemTray.setQmlEngine(&engine);
    engine.setInitialProperties({
        {QStringLiteral("systemTray"), QVariant::fromValue(&systemTray)}
    });

    engine.rootContext()->setContextObject(new KLocalizedContext(&engine));
    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &AppSettings::instance());
    engine.loadFromModule("org.checkd", "Main");

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    QQuickWindow *mainWindow = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    systemTray.setAssociatedWindow(mainWindow);

    NotificationManager::instance().setAssociatedWindow(mainWindow);
    engine.rootContext()->setContextProperty(QStringLiteral("notificationManager"), &NotificationManager::instance());
    engine.rootContext()->setContextProperty(QStringLiteral("syncManager"), &SyncManager::instance());
    NotificationManager::instance().resetNotifications();
    NotificationManager::instance().checkNotifications();

    if (SyncManager::instance().isSignedIn()) {
        QTimer::singleShot(1000, &SyncManager::instance(), &SyncManager::sync);
    }

    return app.exec();
}
