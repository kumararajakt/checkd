pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

SettingsCard {
    visible: SyncManager.available
    title: qsTr("Google Sync")

    ColumnLayout {
        Layout.fillWidth: true
        spacing: Theme.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.mediumSpacing

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.tinySpacing

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Google Calendar Sync")
                    font.pixelSize: Theme.bodyFontSize
                    font.bold: true
                    elide: Text.ElideRight
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: {
                        if (!SyncManager.signedIn) {
                            return qsTr("Sync your lists and tasks with Google Calendar");
                        }
                        const account = SyncManager.accountEmail !== ""
                                        ? SyncManager.accountEmail
                                        : qsTr("Connected");
                        if (SyncManager.syncing) {
                            return qsTr("%1 · Syncing…").arg(account);
                        }
                        if (SyncManager.lastSyncTime !== "") {
                            return qsTr("%1 · Last synced %2").arg(account, SyncManager.lastSyncTime);
                        }
                        return account;
                    }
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
                text: SyncManager.syncing ? qsTr("Syncing…") : qsTr("Sync Now")
                enabled: !SyncManager.syncing
                onClicked: SyncManager.sync()
            }

            Button {
                visible: SyncManager.signedIn
                text: qsTr("Sign Out")
                enabled: !SyncManager.syncing
                onClicked: SyncManager.signOut()
            }
        }

        Label {
            visible: SyncManager.lastError !== ""
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: SyncManager.lastError
            font.pixelSize: Theme.smallFontSize
            color: Theme.dangerColor
        }
    }
}
