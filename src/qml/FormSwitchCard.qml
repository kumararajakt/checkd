pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

RowLayout {
    id: root

    property string title: ""
    property string description: ""
    property bool checked: false

    signal toggled(bool checked)

    Layout.fillWidth: true
    spacing: Theme.mediumSpacing

    ColumnLayout {
        Layout.fillWidth: true
        spacing: Theme.tinySpacing

        Label {
            Layout.fillWidth: true
            text: root.title
            font.pixelSize: Theme.bodyFontSize
            font.bold: true
            elide: Text.ElideRight
        }

        Label {
            visible: root.description.length > 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: root.description
            font.pixelSize: Theme.smallFontSize
            color: Theme.mutedTextColor
        }
    }

    Switch {
        checked: root.checked
        onToggled: root.toggled(checked)
    }
}
