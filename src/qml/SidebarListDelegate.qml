pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.checkd

QQC2.ItemDelegate {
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
            let view = delegateItem.parentView;
            let idx = delegateItem.index;
            let wasCurrent = (view && view.currentIndex === idx);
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

    padding: Kirigami.Units.largeSpacing

    highlighted: ListView.isCurrentItem

    onClicked: {
        if (parentView) {
            parentView.currentIndex = delegateItem.index;
        }
    }

    onDoubleClicked: startEditing()

    contentItem: RowLayout {
        spacing: Kirigami.Units.smallSpacing

        // color rectange
        Rectangle {
            id: colorSwatch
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

        // simple space between color and label
        Item {
            implicitWidth: 4
            implicitHeight: 4
        }

        // label
        QQC2.Label {
            visible: !delegateItem.isEditing
            text: delegateItem.label
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        // text field for inline editing
        QQC2.TextField {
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

        // overdue indicator
        Rectangle {
            id: overdueIndicator
            visible: !delegateItem.isEditing && delegateItem.hasOverdue
            implicitWidth: Math.max(18, overdueCountLabel.implicitWidth + Kirigami.Units.smallSpacing * 2)
            implicitHeight: 18
            radius: height / 2
            color: Kirigami.Theme.negativeBackgroundColor
            border.width: 1
            border.color: Kirigami.Theme.negativeTextColor

            QQC2.Label {
                id: overdueCountLabel
                anchors.centerIn: parent
                text: delegateItem.overdueCount > 99 ? "99+" : String(delegateItem.overdueCount)
                font.pixelSize: Kirigami.Theme.smallFont.pixelSize
                font.bold: true
                color: Kirigami.Theme.negativeTextColor
            }

            QQC2.ToolTip.text: qsTr("%n overdue task(s)", "", delegateItem.overdueCount)
            QQC2.ToolTip.visible: overdueHoverHandler.hovered

            HoverHandler {
                id: overdueHoverHandler
            }
        }

        // delete icon
        QQC2.ToolButton {
            id: deleteBtn
            visible: !delegateItem.isEditing
            icon.name: "edit-delete"
            icon.width: Kirigami.Units.iconSizes.small
            icon.height: Kirigami.Units.iconSizes.small
            flat: true
            implicitWidth: Kirigami.Units.iconSizes.medium
            implicitHeight: Kirigami.Units.iconSizes.medium
            opacity: delegateItem.hovered || deleteBtn.hovered ? 1.0 : 0.5
            Behavior on opacity {
                NumberAnimation { duration: Kirigami.Units.shortDuration }
            }

            QQC2.ToolTip.text: qsTr("Delete")
            QQC2.ToolTip.visible: hovered

            onClicked: delegateItem.removeThis()
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: contextMenu.popup()
    }

    QQC2.Menu {
        id: contextMenu

        QQC2.MenuItem {
            text: qsTr("Edit")
            icon.name: "document-edit"
            onTriggered: delegateItem.startEditing()
        }

        QQC2.MenuItem {
            text: qsTr("Change Color")
            icon.name: "color-picker"
            onTriggered: {
                colorPopup.selectedColor = delegateItem.modelColor !== "" ? delegateItem.modelColor : "#3b82f6";
                colorPopup.open();
            }
        }

        QQC2.MenuItem {
            text: qsTr("Delete")
            icon.name: "edit-delete"
            onTriggered: delegateItem.removeThis()
        }
    }

    ColorPickerPopup {
        id: colorPopup
        parent: QQC2.Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0
        onColorPicked: newColor => {
            delegateItem.updateColor(newColor);
        }
    }
}
