pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

SettingsCard {
    title: qsTr("Application")

    FormSwitchCard {
        title: qsTr("Close to tray")
        description: qsTr("Keep the application running in the system tray when closing the window")
        checked: AppSettings.closeToTray
        onToggled: isChecked => {
            AppSettings.closeToTray = isChecked;
        }
    }

    MenuSeparator {
        Layout.fillWidth: true
    }

    FormSwitchCard {
        title: qsTr("Autostart")
        description: qsTr("Start CheckD automatically on system startup")
        checked: AppSettings.autostart
        onToggled: isChecked => {
            AppSettings.autostart = isChecked;
        }
    }
}
