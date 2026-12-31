pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import org.checkd

SettingsCard {
    visible: SyncManager.available
    title: qsTr("Google Sync")

    FormCard.AbstractFormDelegate {
        background: null
        contentItem: ColumnLayout {
            spacing: Kirigami.Units.smallSpacing

            RowLayout {
                Layout.fillWidth: true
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
                    text: SyncManager.syncing ? qsTr("Syncing…") : qsTr("Sync Now")
                    enabled: !SyncManager.syncing
                    onClicked: SyncManager.sync()
                }

                QQC2.Button {
                    visible: SyncManager.signedIn
                    text: qsTr("Sign Out")
                    enabled: !SyncManager.syncing
                    onClicked: SyncManager.signOut()
                }
            }

            QQC2.Label {
                visible: SyncManager.lastError !== ""
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: SyncManager.lastError
                color: Kirigami.Theme.negativeTextColor
            }
        }
    }
}
