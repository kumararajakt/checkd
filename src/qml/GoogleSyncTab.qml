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
            text: qsTr("Google Account")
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
                    Label {
                        text: qsTr("Status")
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Label {
                        text: SyncManager.signedIn
                              ? (SyncManager.accountEmail !== "" ? SyncManager.accountEmail : qsTr("Connected"))
                              : qsTr("Not connected")
                        color: SyncManager.signedIn ? Theme.textColor : Theme.mutedTextColor
                    }
                }

                MenuSeparator {
                    Layout.fillWidth: true
                    visible: SyncManager.signedIn && SyncManager.lastSyncTime !== ""
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: SyncManager.signedIn && SyncManager.lastSyncTime !== ""
                    Label {
                        text: qsTr("Last Synced")
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Label {
                        text: SyncManager.lastSyncTime
                        color: Theme.mutedTextColor
                    }
                }

                MenuSeparator {
                    Layout.fillWidth: true
                    visible: SyncManager.lastError !== ""
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    visible: SyncManager.lastError !== ""
                    spacing: Theme.tinySpacing

                    Label {
                        text: qsTr("Status Message")
                        font.bold: true
                        color: Theme.dangerColor
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: SyncManager.lastError
                        color: Theme.dangerColor
                    }
                }
            }
        }

        Label {
            text: qsTr("Sync Controls")
            font.pixelSize: Theme.headingFontSize
            font.bold: true
            color: Theme.textColor
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.mediumSpacing

            Button {
                visible: !SyncManager.signedIn
                text: qsTr("Sign in with Google")
                highlighted: true
                onClicked: SyncManager.signIn()
            }

            Button {
                visible: SyncManager.signedIn
                text: SyncManager.syncing ? qsTr("Syncing…") : qsTr("Sync Now")
                enabled: !SyncManager.syncing
                highlighted: true
                onClicked: SyncManager.sync()
            }

            Button {
                visible: SyncManager.signedIn
                text: qsTr("Sign Out")
                onClicked: SyncManager.signOut()
            }

            Item { Layout.fillWidth: true }
        }
    }
}
