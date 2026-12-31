pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

RowLayout {
    id: root

    property alias text: field.text
    property alias placeholderText: field.placeholderText
    property alias inputField: field
    property bool showSubmitButton: false
    property bool showClearButton: true

    signal accepted(string text)
    signal cleared()

    spacing: Theme.smallSpacing

    function forceActiveFocus() {
        field.forceActiveFocus();
    }

    function clear() {
        field.clear();
    }

    TextField {
        id: field
        Layout.fillWidth: true
        selectByMouse: true

        Keys.onEscapePressed: {
            field.clear();
            root.cleared();
        }

        onAccepted: {
            root.accepted(field.text);
        }
    }

    ToolButton {
        id: addBtn
        visible: root.showSubmitButton && field.text.trim().length > 0
        text: "✓"
        onClicked: root.accepted(field.text)

        HoverToolTip {
            text: qsTr("Add")
            visible: addBtn.hovered && !addBtn.pressed
        }
    }

    ToolButton {
        id: clearBtn
        visible: root.showClearButton && field.text.length > 0
        text: "✕"
        onClicked: {
            field.clear();
            root.cleared();
        }

        HoverToolTip {
            text: qsTr("Clear")
            visible: clearBtn.hovered && !clearBtn.pressed
        }
    }
}
