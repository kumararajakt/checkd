pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

ItemDelegate {
    id: delegateItem

    required property string modelColor
    required property string label
    required property int index
    required property bool hasOverdue
    required property int overdueCount

    readonly property ListView parentView: delegateItem.ListView.view
    readonly property var listModel: parentView ? parentView.model : null

    property bool isEditing: false

    function startEditing() {
        isEditing = true;
        editField.text = delegateItem.label;
        Qt.callLater(() => {
            editField.forceActiveFocus();
            editField.selectAll();
        });
    }

    function saveEdit(newText: string) {
        newText = newText.trim();
        if (newText.length > 0) {
            delegateItem.label = newText;
            if (delegateItem.listModel && typeof delegateItem.listModel.setProperty === "function") {
                delegateItem.listModel.setProperty(delegateItem.index, "label", newText);
            }
        }
        delegateItem.isEditing = false;
    }

    function updateColor(newColor: string) {
        delegateItem.modelColor = newColor;
        if (delegateItem.listModel && typeof delegateItem.listModel.setProperty === "function") {
            delegateItem.listModel.setProperty(delegateItem.index, "modelColor", newColor);
        }
    }

    function removeThis() {
        if (delegateItem.listModel && typeof delegateItem.listModel.remove === "function") {
            const view = delegateItem.parentView;
            const idx = delegateItem.index;
            const wasCurrent = (view && view.currentIndex === idx);
            delegateItem.listModel.remove(idx);
            if (view) {
                if (wasCurrent) {
                    view.currentIndex = -1;
                    AppSettings.lastSelectedListId = "";
                } else if (view.currentIndex > idx) {
                    view.currentIndex -= 1;
                }
            }
        }
    }

    width: parentView ? parentView.width : implicitWidth
    padding: Theme.mediumSpacing
    leftPadding: Theme.largeSpacing
    rightPadding: Theme.mediumSpacing
    highlighted: ListView.isCurrentItem

    background: Rectangle {
        color: delegateItem.highlighted
               ? Theme.selectedBg
               : (delegateItem.hovered ? Theme.hoverBg : "transparent")
        Behavior on color {
            ColorAnimation { duration: Theme.shortDuration }
        }
    }

    onClicked: {
        if (parentView) {
            parentView.currentIndex = delegateItem.index;
        }
    }

    onDoubleClicked: startEditing()

    contentItem: RowLayout {
        spacing: Theme.mediumSpacing

        Rectangle {
            implicitWidth: 12
            implicitHeight: 12
            radius: 4
            color: delegateItem.modelColor !== "" ? delegateItem.modelColor : "#3b82f6"

            MouseArea {
                anchors.fill: parent
                anchors.margins: -4
                cursorShape: Qt.PointingHandCursor
                onDoubleClicked: {
                    colorPopup.selectedColor = delegateItem.modelColor !== "" ? delegateItem.modelColor : "#3b82f6";
                    colorPopup.open();
                }
            }
        }

        Label {
            visible: !delegateItem.isEditing
            text: delegateItem.label
            Layout.fillWidth: true
            elide: Text.ElideRight
            color: Theme.textColor
            font.pixelSize: Theme.bodyFontSize
        }

        TextField {
            id: editField
            visible: delegateItem.isEditing
            Layout.fillWidth: true
            text: delegateItem.label
            selectByMouse: true

            onAccepted: delegateItem.saveEdit(text)
            Keys.onEscapePressed: {
                text = delegateItem.label;
                delegateItem.isEditing = false;
            }
            onActiveFocusChanged: {
                if (!activeFocus && delegateItem.isEditing) {
                    delegateItem.saveEdit(text);
                }
            }
        }

        Rectangle {
            visible: !delegateItem.isEditing && delegateItem.hasOverdue
            implicitWidth: Math.max(18, overdueCountLabel.implicitWidth + Theme.smallSpacing * 2)
            implicitHeight: 18
            radius: height / 2
            color: Qt.rgba(Theme.dangerColor.r, Theme.dangerColor.g, Theme.dangerColor.b, 0.15)
            border.width: 1
            border.color: Theme.dangerColor

            Label {
                id: overdueCountLabel
                anchors.centerIn: parent
                text: delegateItem.overdueCount > 99 ? "99+" : String(delegateItem.overdueCount)
                font.pixelSize: Theme.smallFontSize
                font.bold: true
                color: Theme.dangerColor
            }

            HoverToolTip {
                text: qsTr("%1 overdue task(s)").arg(delegateItem.overdueCount)
                visible: overdueHoverHandler.hovered
            }

            HoverHandler {
                id: overdueHoverHandler
            }
        }

        ToolButton {
            id: deleteBtn
            visible: !delegateItem.isEditing
            text: "✕"
            flat: true
            implicitWidth: 26
            implicitHeight: 26
            opacity: delegateItem.hovered || deleteBtn.hovered ? 1.0 : 0.45
            Behavior on opacity {
                NumberAnimation { duration: 120 }
            }

            HoverToolTip {
                text: qsTr("Delete")
                visible: deleteBtn.hovered && !deleteBtn.pressed
            }

            onClicked: delegateItem.removeThis()
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: contextMenu.popup()
    }

    Menu {
        id: contextMenu

        MenuItem {
            text: qsTr("Rename")
            onTriggered: delegateItem.startEditing()
        }

        MenuItem {
            text: qsTr("Change Color")
            onTriggered: {
                colorPopup.selectedColor = delegateItem.modelColor !== "" ? delegateItem.modelColor : "#3b82f6";
                colorPopup.open();
            }
        }

        MenuSeparator {}

        MenuItem {
            text: qsTr("Move Up")
            enabled: delegateItem.index > 0
            onTriggered: {
                if (delegateItem.listModel && typeof delegateItem.listModel.move === "function") {
                    delegateItem.listModel.move(delegateItem.index, delegateItem.index - 1);
                }
            }
        }

        MenuItem {
            text: qsTr("Move Down")
            enabled: delegateItem.parentView && delegateItem.index < delegateItem.parentView.count - 1
            onTriggered: {
                if (delegateItem.listModel && typeof delegateItem.listModel.move === "function") {
                    delegateItem.listModel.move(delegateItem.index, delegateItem.index + 1);
                }
            }
        }

        MenuSeparator {}

        MenuItem {
            text: qsTr("Delete")
            onTriggered: delegateItem.removeThis()
        }
    }

    ColorPickerPopup {
        id: colorPopup
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0
        onColorPicked: newColor => {
            delegateItem.updateColor(newColor);
        }
    }
}
