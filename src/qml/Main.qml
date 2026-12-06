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
            Platform.MenuItem { text: qsTr("New List") }
            Platform.MenuItem { text: qsTr("New Task") }
            Platform.MenuSeparator {}
            Platform.MenuItem { text: qsTr("Settings") }
            Platform.MenuSeparator {}
            Platform.MenuItem { text: qsTr("Quit") }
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

    Label {
        anchors.centerIn: parent
        text: qsTr("CheckD — Pure Qt QML UI")
    }
}
