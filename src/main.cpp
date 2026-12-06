#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>
#include <QtQml>

#ifdef CHECKD_UI_KIRIGAMI
#include <KIconTheme>
#include <KLocalizedContext>
#include <KLocalizedString>
#endif

#include "appsettings.h"
#include "databasemanager.h"
#include "notificationmanager.h"
#include "sidebarlistmodel.h"
#include "syncmanager.h"
#include "systemtray.h"
#include "taskfilterproxymodel.h"
#include "tasklistmodel.h"

int main(int argc, char *argv[])
{
#if defined(Q_OS_LINUX)
    if (!qEnvironmentVariableIsSet("MALLOC_ARENA_MAX")) {
        qputenv("MALLOC_ARENA_MAX", "2");
    }
#endif
    qSetMessagePattern(QStringLiteral("%{time hh:mm:ss.zzz} [%{type}] %{message}"));

#ifdef CHECKD_UI_KIRIGAMI
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("checkd"));
    KIconTheme::initTheme();
#endif

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("checkd"));
    QApplication::setDesktopFileName(QStringLiteral("com.kumar.checkd"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("com.kumar.checkd"), QIcon::fromTheme(QStringLiteral("checkd"))));

    DatabaseManager::instance().initialize();
    app.setQuitOnLastWindowClosed(false);

#ifdef CHECKD_UI_KIRIGAMI
    QApplication::setStyle(QStringLiteral("breeze"));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }
    constexpr const char *qmlModuleUri = "org.checkd";
#else
    if (QIcon::fallbackThemeName().isEmpty()) {
        QIcon::setFallbackThemeName(QStringLiteral("breeze"));
    }
    constexpr const char *qmlModuleUri = "org.checkd.qt";
#endif

    qmlRegisterType<SidebarListModel>(qmlModuleUri, 1, 0, "SidebarListModel");
    qmlRegisterType<TaskListModel>(qmlModuleUri, 1, 0, "TaskListModel");
    qmlRegisterType<TaskFilterProxyModel>(qmlModuleUri, 1, 0, "TaskFilterProxyModel");
    qmlRegisterSingletonInstance(qmlModuleUri, 1, 0, "AppSettings", &AppSettings::instance());
    qmlRegisterSingletonInstance(qmlModuleUri, 1, 0, "SyncManager", &SyncManager::instance());

    QQmlApplicationEngine engine;

    SystemTray systemTray(nullptr, &app);
    systemTray.setQmlEngine(&engine);
    engine.setInitialProperties({
        {QStringLiteral("systemTray"), QVariant::fromValue(&systemTray)}
    });

#ifdef CHECKD_UI_KIRIGAMI
    engine.rootContext()->setContextObject(new KLocalizedContext(&engine));
#endif

    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &AppSettings::instance());
    engine.rootContext()->setContextProperty(QStringLiteral("syncManager"), &SyncManager::instance());

    engine.loadFromModule(qmlModuleUri, "Main");

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    QQuickWindow *mainWindow = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    systemTray.setAssociatedWindow(mainWindow);

    NotificationManager::instance().setAssociatedWindow(mainWindow);
    engine.rootContext()->setContextProperty(QStringLiteral("notificationManager"), &NotificationManager::instance());
#ifndef CHECKD_UI_KIRIGAMI
    QObject::connect(&NotificationManager::instance(), &NotificationManager::notificationRequested,
                     &systemTray, &SystemTray::showNotification);
#endif
    NotificationManager::instance().resetNotifications();
    NotificationManager::instance().checkNotifications();

    if (SyncManager::instance().isSignedIn()) {
        QTimer::singleShot(1000, &SyncManager::instance(), &SyncManager::sync);
    }

    return app.exec();
}
