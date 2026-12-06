pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigamiaddons.formcard as FormCard
import org.checkd

FormCard.FormCardPage {
    id: root

    title: qsTr("General")

    FormCard.FormHeader {
        title: qsTr("Application")
    }

    FormCard.FormCard {
        FormCard.FormSwitchDelegate {
            id: closeToTraySwitch
            text: qsTr("Close to tray")
            description: qsTr("Keep the application running in the system tray when closing the window")
            checked: AppSettings.closeToTray
            onToggled: {
                AppSettings.closeToTray = checked;
            }
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormSwitchDelegate {
            id: autostartSwitch
            text: qsTr("Autostart")
            description: qsTr("Start CheckD automatically on system startup")
            checked: AppSettings.autostart
            onToggled: {
                AppSettings.autostart = checked;
            }
        }
    }

    FormCard.FormHeader {
        visible: SyncManager.available
        title: qsTr("Google Sync")
    }

    FormCard.FormCard {
        visible: SyncManager.available

        FormCard.AbstractFormDelegate {
            background: null
            contentItem: RowLayout {
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    QQC2.Label {
                        text: qsTr("Google Calendar Sync")
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    QQC2.Label {
                        text: SyncManager.signedIn
                              ? (SyncManager.accountEmail !== "" ? SyncManager.accountEmail : qsTr("Connected"))
                              : qsTr("Sync your lists and tasks with Google Calendar")
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }
                }

                QQC2.Button {
                    visible: !SyncManager.signedIn
                    text: qsTr("Sign In")
                    onClicked: SyncManager.signIn()
                }

                QQC2.Button {
                    visible: SyncManager.signedIn
                    text: qsTr("Sign Out")
                    onClicked: SyncManager.signOut()
                }
            }
        }
    }
}
