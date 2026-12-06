pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Dialog {
    id: root

    modal: true
    focus: true
    dim: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    title: qsTr("Settings")
    width: 520
    height: 400
    padding: Theme.largeSpacing
    standardButtons: Dialog.Close

    contentItem: ColumnLayout {
        spacing: Theme.mediumSpacing

        TabBar {
            id: tabBar
            Layout.fillWidth: true

            TabButton {
                text: qsTr("General")
            }

            TabButton {
                visible: SyncManager.available
                width: visible ? implicitWidth : 0
                text: qsTr("Google Sync")
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabBar.currentIndex

            GeneralSettingsTab {}
            GoogleSyncTab {
                visible: SyncManager.available
            }
        }
    }
}
