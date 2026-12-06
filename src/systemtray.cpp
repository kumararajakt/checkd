#include "systemtray.h"
#include "appsettings.h"

#include <QApplication>
#include <QCloseEvent>
#include <QIcon>
#include <QMenu>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QTimer>

#ifdef CHECKD_UI_KIRIGAMI
#include <KLocalizedString>
#include <KStatusNotifierItem>
#else
#include <QSystemTrayIcon>
#endif

#if defined(Q_OS_LINUX)
#include <malloc.h>
#endif

SystemTray::SystemTray(QQuickWindow *window, QObject *parent)
    : QObject(parent)
{
    setupTray();

    if (window) {
        setAssociatedWindow(window);
    }
}

SystemTray::~SystemTray()
{
#ifndef CHECKD_UI_KIRIGAMI
    delete m_trayMenu;
#endif
}

void SystemTray::setAssociatedWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }

    if (m_window) {
        m_window->removeEventFilter(this);
    }

    m_window = window;

    if (m_window) {
        m_window->installEventFilter(this);
#ifdef CHECKD_UI_KIRIGAMI
        if (m_trayItem) {
            m_trayItem->setAssociatedWindow(m_window);
        }
#endif
        connect(m_window, &QWindow::visibleChanged, this, [this](bool visible) {
            if (m_toggleAction) {
                m_toggleAction->setText(visible ? tr("Hide CheckD") : tr("Open CheckD"));
            }
            if (!visible) {
                QTimer::singleShot(150, this, &SystemTray::trimMemory);
            }
        });
        if (m_toggleAction) {
            m_toggleAction->setText(m_window->isVisible() ? tr("Hide CheckD") : tr("Open CheckD"));
        }
    }
}

void SystemTray::setQmlEngine(QQmlEngine *engine)
{
    m_engine = engine;
}

void SystemTray::setupTray()
{
    const QString iconName = QIcon::hasThemeIcon(QStringLiteral("com.kumar.checkd"))
        ? QStringLiteral("com.kumar.checkd")
        : (QIcon::hasThemeIcon(QStringLiteral("checkd"))
            ? QStringLiteral("checkd")
            : (QIcon::hasThemeIcon(QStringLiteral("checkbox"))
                ? QStringLiteral("checkbox")
                : QStringLiteral("view-list-symbolic")));

#ifdef CHECKD_UI_KIRIGAMI
    m_trayItem = new KStatusNotifierItem(QStringLiteral("com.kumar.checkd"), this);
    m_trayItem->setCategory(KStatusNotifierItem::ApplicationStatus);
    m_trayItem->setStatus(KStatusNotifierItem::Active);
    m_trayItem->setTitle(QStringLiteral("CheckD"));
    m_trayItem->setToolTipTitle(QStringLiteral("CheckD"));
    m_trayItem->setToolTipSubTitle(i18n("Task & Todo Manager"));

    m_trayItem->setIconByName(iconName);
    m_trayItem->setToolTipIconByName(iconName);

    QMenu *menu = m_trayItem->contextMenu();
    if (menu) {
        m_toggleAction = new QAction(i18n("Open CheckD"), this);
        m_toggleAction->setIcon(QIcon::fromTheme(QStringLiteral("window-duplicate")));
        connect(m_toggleAction, &QAction::triggered, this, &SystemTray::toggleWindow);

        auto *settingsAction = new QAction(i18n("Settings…"), this);
        settingsAction->setIcon(QIcon::fromTheme(QStringLiteral("settings-configure")));
        connect(settingsAction, &QAction::triggered, this, [this]() {
            showWindow();
            Q_EMIT openSettingsRequested();
        });

        if (!menu->actions().isEmpty()) {
            menu->insertAction(menu->actions().first(), m_toggleAction);
            menu->insertAction(menu->actions().at(1), settingsAction);
            menu->insertSeparator(menu->actions().at(2));
        } else {
            menu->addAction(m_toggleAction);
            menu->addAction(settingsAction);
        }
    }

    connect(m_trayItem, &KStatusNotifierItem::quitRequested, this, &SystemTray::onQuitRequested);
#else
    m_trayIcon = new QSystemTrayIcon(this);
    QIcon trayIcon = QIcon::fromTheme(iconName);
    if (trayIcon.isNull()) {
        trayIcon = QApplication::windowIcon();
    }
    m_trayIcon->setIcon(trayIcon);
    m_trayIcon->setToolTip(tr("CheckD — Task & Todo Manager"));

    m_trayMenu = new QMenu();
    m_toggleAction = new QAction(tr("Open CheckD"), this);
    m_toggleAction->setIcon(QIcon::fromTheme(QStringLiteral("window-duplicate")));
    connect(m_toggleAction, &QAction::triggered, this, &SystemTray::toggleWindow);

    auto *settingsAction = new QAction(tr("Settings…"), this);
    settingsAction->setIcon(QIcon::fromTheme(QStringLiteral("settings-configure")));
    connect(settingsAction, &QAction::triggered, this, [this]() {
        showWindow();
        Q_EMIT openSettingsRequested();
    });

    auto *quitAction = new QAction(tr("Quit"), this);
    quitAction->setIcon(QIcon::fromTheme(QStringLiteral("application-exit")));
    connect(quitAction, &QAction::triggered, this, &SystemTray::onQuitRequested);

    m_trayMenu->addAction(m_toggleAction);
    m_trayMenu->addAction(settingsAction);
    m_trayMenu->addSeparator();
    m_trayMenu->addAction(quitAction);

    m_trayIcon->setContextMenu(m_trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::MiddleClick) {
            toggleWindow();
        }
    });
    m_trayIcon->show();
#endif
}

void SystemTray::toggleWindow()
{
    if (!m_window) {
        return;
    }

    if (m_window->isVisible()) {
        hideWindow();
    } else {
        showWindow();
    }
}

void SystemTray::hideWindow()
{
#ifdef CHECKD_UI_KIRIGAMI
    if (m_trayItem) {
        m_trayItem->hideAssociatedWindow();
    } else
#endif
    if (m_window) {
        m_window->hide();
    }
}

void SystemTray::trimMemory()
{
    if (m_window && m_window->isVisible()) {
        return;
    }
    if (m_window) {
        m_window->releaseResources();
    }
    if (m_engine) {
        m_engine->trimComponentCache();
        m_engine->collectGarbage();
    }
#if defined(Q_OS_LINUX)
    malloc_trim(0);
#endif
}

void SystemTray::showWindow()
{
#ifdef CHECKD_UI_KIRIGAMI
    if (m_trayItem) {
        m_trayItem->activate();
    } else
#endif
    if (m_window) {
        m_window->show();
        m_window->raise();
        m_window->requestActivate();
    }
}

void SystemTray::showNotification(const QString &title, const QString &message)
{
#ifdef CHECKD_UI_KIRIGAMI
    if (m_trayItem) {
        m_trayItem->showMessage(title, message, m_trayItem->iconName(), 5000);
    }
#else
    if (m_trayIcon) {
        m_trayIcon->showMessage(title, message, QSystemTrayIcon::Information, 5000);
    }
#endif
}

void SystemTray::onQuitRequested()
{
    m_isQuitting = true;
    qApp->quit();
}

bool SystemTray::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window && event->type() == QEvent::Close) {
        if (!m_isQuitting) {
            if (AppSettings::instance().closeToTray()) {
                event->ignore();
                hideWindow();
                return true;
            } else {
                m_isQuitting = true;
                qApp->quit();
                return true;
            }
        }
    }
    return QObject::eventFilter(watched, event);
}
