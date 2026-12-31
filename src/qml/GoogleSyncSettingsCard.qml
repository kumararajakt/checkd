pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

SettingsCard {
    visible: SyncManager.available
    title: qsTr("Google Sync")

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
