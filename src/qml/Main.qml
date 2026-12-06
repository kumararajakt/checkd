pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform
import org.checkd.qt

ApplicationWindow {
    id: root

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
            Platform.MenuItem { text: qsTr("New Task") }
            Platform.MenuSeparator {}
            Platform.MenuItem { text: qsTr("Settings") }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("Quit")
                onTriggered: Qt.quit()
            }
        }

        Platform.Menu {
            title: qsTr("&Edit")
            Platform.MenuItem { text: qsTr("Undo") }
            Platform.MenuItem { text: qsTr("Redo") }
        }

        Platform.Menu {
            title: qsTr("&View")
            Platform.MenuItem { text: qsTr("Show Sidebar") }
            Platform.MenuItem { text: qsTr("Show Completed Tasks") }
        }

        Platform.Menu {
            title: qsTr("&Help")
            Platform.MenuItem { text: qsTr("About CheckD") }
        }
    }

    SplitView {
        id: splitView
        anchors.fill: parent
        orientation: Qt.Horizontal

        Item {
            SplitView.preferredWidth: 260
            SplitView.minimumWidth: 200
            SplitView.maximumWidth: 380

            SidebarView {
                id: sidebar
                anchors.fill: parent
            }

            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: Theme.borderColor
            }
        }

        Rectangle {
            id: contentPane
            SplitView.fillWidth: true
            color: Theme.baseBg

            EmptyState {
                anchors.fill: parent
                text: sidebar.currentItem ? sidebar.currentItem.label : qsTr("Tasks")
                explanation: sidebar.currentItem
                             ? qsTr("Task list for \"%1\" coming in Phase 4").arg(sidebar.currentItem.label)
                             : qsTr("Select or create a list in the sidebar")
            }
        }
    }
}
