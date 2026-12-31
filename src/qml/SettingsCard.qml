pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

ColumnLayout {
    id: root

    property string title: ""
    default property alias content: contentColumn.data

    Layout.fillWidth: true
    spacing: Theme.mediumSpacing

    Label {
        visible: root.title.length > 0
        Layout.fillWidth: true
        text: root.title
        font.pixelSize: Theme.headingFontSize
        font.bold: true
        color: Theme.textColor
    }

    Frame {
        Layout.fillWidth: true
        padding: Theme.largeSpacing

        ColumnLayout {
            id: contentColumn
            width: parent.width
            spacing: Theme.mediumSpacing
        }
    }
}
