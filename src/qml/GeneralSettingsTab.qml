pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

ScrollView {
    id: root
    contentWidth: availableWidth

    ColumnLayout {
        width: root.availableWidth
        spacing: Theme.largeSpacing

        Label {
            text: qsTr("Application")
            font.pixelSize: Theme.headingFontSize
            font.bold: true
            color: Theme.textColor
        }

        Frame {
            Layout.fillWidth: true
            padding: Theme.largeSpacing

            ColumnLayout {
                width: parent.width
                spacing: Theme.mediumSpacing

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.mediumSpacing

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Theme.tinySpacing

                        Label {
                            text: qsTr("Close to tray")
                            font.pixelSize: Theme.bodyFontSize
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: qsTr("Keep the application running in the system tray when closing the window")
                            font.pixelSize: Theme.smallFontSize
                            color: Theme.mutedTextColor
                        }
                    }

                    Switch {
                        checked: AppSettings.closeToTray
                        onToggled: AppSettings.closeToTray = checked
                    }
                }

                MenuSeparator { Layout.fillWidth: true }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.mediumSpacing

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: Theme.tinySpacing

                        Label {
                            text: qsTr("Autostart")
                            font.pixelSize: Theme.bodyFontSize
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: qsTr("Start CheckD automatically on system startup")
                            font.pixelSize: Theme.smallFontSize
                            color: Theme.mutedTextColor
                        }
                    }

                    Switch {
                        checked: AppSettings.autostart
                        onToggled: AppSettings.autostart = checked
                    }
                }
            }
        }

        Label {
            visible: SyncManager.available
            text: qsTr("Google Sync")
            font.pixelSize: Theme.headingFontSize
            font.bold: true
            color: Theme.textColor
        }

        Frame {
            visible: SyncManager.available
            Layout.fillWidth: true
            padding: Theme.largeSpacing

            RowLayout {
                width: parent.width
                spacing: Theme.mediumSpacing

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.tinySpacing

                    Label {
                        text: qsTr("Google Calendar Sync")
                        font.pixelSize: Theme.bodyFontSize
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: SyncManager.signedIn
                              ? (SyncManager.accountEmail !== "" ? SyncManager.accountEmail : qsTr("Connected"))
                              : qsTr("Sync your lists and tasks with Google Calendar")
                        font.pixelSize: Theme.smallFontSize
                        color: Theme.mutedTextColor
                    }
                }

                Button {
                    visible: !SyncManager.signedIn
                    text: qsTr("Sign In")
                    highlighted: true
                    onClicked: SyncManager.signIn()
                }

                Button {
                    visible: SyncManager.signedIn
                    text: qsTr("Sign Out")
                    onClicked: SyncManager.signOut()
                }
            }
        }
    }
}
