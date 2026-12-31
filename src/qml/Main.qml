pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Qt.labs.platform as Platform
import org.checkd.qt

ApplicationWindow {
    id: root
    required property var systemTray

    width: 1040
    height: 720
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: qsTr("CheckD")

    Platform.MenuBar {
        Platform.Menu {
            title: qsTr("&File")
            Platform.MenuItem {
                text: qsTr("New List")
                onTriggered: sidebar.focusNewList()
            }
            Platform.MenuItem {
                text: qsTr("New Task")
                onTriggered: taskPage.focusNewTask()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("Settings")
                onTriggered: settingsDialog.open()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("Quit")
                onTriggered: Qt.quit()
            }
        }

        Platform.Menu {
            title: qsTr("&Edit")
            Platform.MenuItem {
                text: qsTr("Undo")
                enabled: root.activeFocusItem !== null
                         && typeof root.activeFocusItem.undo === "function"
                         && Boolean(root.activeFocusItem.canUndo)
                onTriggered: {
                    if (root.activeFocusItem && typeof root.activeFocusItem.undo === "function") {
                        root.activeFocusItem.undo();
                    }
                }
            }
            Platform.MenuItem {
                text: qsTr("Redo")
                enabled: root.activeFocusItem !== null
                         && typeof root.activeFocusItem.redo === "function"
                         && Boolean(root.activeFocusItem.canRedo)
                onTriggered: {
                    if (root.activeFocusItem && typeof root.activeFocusItem.redo === "function") {
                        root.activeFocusItem.redo();
                    }
                }
            }
        }

        Platform.Menu {
            title: qsTr("&View")
            Platform.MenuItem {
                text: qsTr("Show Sidebar")
                onTriggered: sidebarPane.visible = !sidebarPane.visible
            }
            Platform.MenuItem {
                text: qsTr("Show Completed Tasks")
                onTriggered: taskPage.completedExpanded = !taskPage.completedExpanded
            }
        }

        Platform.Menu {
            title: qsTr("&Help")
            Platform.MenuItem {
                text: qsTr("About CheckD")
                onTriggered: aboutDialog.open()
            }
        }
    }

    SplitView {
        id: splitView
        anchors.fill: parent
        orientation: Qt.Horizontal

        Item {
            id: sidebarPane
            SplitView.preferredWidth: 260
            SplitView.minimumWidth: 200
            SplitView.maximumWidth: 380

            SidebarView {
                id: sidebar
                anchors.fill: parent
                onHideSidebarRequested: sidebarPane.visible = false
            }

            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: Theme.borderColor
            }
        }

        TaskListPage {
            id: taskPage
            SplitView.fillWidth: true
            selectedListIndex: sidebar.currentIndex
            listsCount: sidebar.count
            selectedList: sidebar.currentItem
            sidebarVisible: sidebarPane.visible

            onCreateListRequested: sidebar.focusNewList()
            onShowSidebarRequested: sidebarPane.visible = true
        }
    }

    SettingsDialog {
        id: settingsDialog
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: Theme.shortDuration }
            NumberAnimation { property: "scale"; from: 0.96; to: 1.0; duration: Theme.shortDuration; easing.type: Easing.OutCubic }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: Theme.shortDuration }
            NumberAnimation { property: "scale"; from: 1.0; to: 0.96; duration: Theme.shortDuration; easing.type: Easing.InCubic }
        }
    }

    AboutDialog {
        id: aboutDialog
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: Theme.shortDuration }
            NumberAnimation { property: "scale"; from: 0.95; to: 1.0; duration: Theme.shortDuration; easing.type: Easing.OutCubic }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: Theme.shortDuration }
            NumberAnimation { property: "scale"; from: 1.0; to: 0.95; duration: Theme.shortDuration; easing.type: Easing.InCubic }
        }
    }

    Connections {
        target: root.systemTray
        function onOpenSettingsRequested() {
            root.show();
            root.raise();
            root.requestActivate();
            settingsDialog.open();
        }
    }
}
