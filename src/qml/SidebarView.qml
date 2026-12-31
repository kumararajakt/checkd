pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Page {
    id: sidebarView

    signal hideSidebarRequested()

    property int _updateTrigger: 0
    property bool _restored: false
    property alias count: navList.count
    property alias currentIndex: navList.currentIndex
    readonly property var currentItem: {
        if (_updateTrigger < 0) {
            return null;
        }
        return (currentIndex >= 0 && currentIndex < navList.count && navList.model)
               ? navList.model.get(currentIndex)
               : null;
    }

    function restoreSelection() {
        if (navList.count > 0) {
            const lastId = AppSettings.lastSelectedListId;
            if (lastId && lastId.length > 0 && navList.model && typeof navList.model.indexOfId === "function") {
                const idx = navList.model.indexOfId(lastId);
                if (idx >= 0) {
                    navList.currentIndex = idx;
                }
            }
            _restored = true;
        }
    }

    function focusNewList() {
        addListDialog.openForNew();
    }

    Connections {
        target: navList.model
        function onDataChanged() {
            sidebarView._updateTrigger++;
        }
        function onModelReset() {
            sidebarView._updateTrigger++;
            sidebarView.restoreSelection();
        }
        function onCountChanged() {
            sidebarView._updateTrigger++;
            sidebarView.restoreSelection();
        }
    }

    background: Rectangle {
        color: Theme.baseBg
    }

    ListView {
        id: navList
        anchors.fill: parent
        clip: true
        currentIndex: -1

        add: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.shortDuration }
        }
        remove: Transition {
            NumberAnimation { property: "opacity"; to: 0; duration: Theme.shortDuration }
        }
        displaced: Transition {
            NumberAnimation { properties: "y"; duration: Theme.shortDuration; easing.type: Easing.OutCubic }
        }

        onCurrentIndexChanged: {
            if (currentIndex >= 0 && currentIndex < navList.count && navList.model) {
                const item = navList.model.get(currentIndex);
                if (item && item.id) {
                    AppSettings.lastSelectedListId = item.id;
                }
            } else if (currentIndex === -1 && sidebarView._restored && navList.count === 0) {
                AppSettings.lastSelectedListId = "";
            }
        }

        model: SidebarListModel {
            id: sidebarModel
        }

        delegate: SidebarListDelegate {}
    }

    footer: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.mediumSpacing
            anchors.rightMargin: Theme.mediumSpacing
            spacing: Theme.smallSpacing

            Button {
                Layout.fillWidth: true
                text: qsTr("+ Add List")
                onClicked: sidebarView.focusNewList()
            }

            ToolButton {
                id: hideSidebarBtn
                icon.name: "go-previous-symbolic"
                icon.color: Theme.textColor
                display: AbstractButton.IconOnly
                onClicked: sidebarView.hideSidebarRequested()

                HoverToolTip {
                    text: qsTr("Hide Sidebar")
                    visible: hideSidebarBtn.hovered && !hideSidebarBtn.pressed
                }
            }
        }
    }

    Dialog {
        id: addListDialog
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0
        width: 340
        modal: true
        focus: true
        dim: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        title: qsTr("New List")
        padding: Theme.largeSpacing

        property string chosenColor: "#3b82f6"

        function openForNew() {
            newListNameField.text = "";
            chosenColor = "#3b82f6";
            open();
            Qt.callLater(() => newListNameField.forceActiveFocus());
        }

        function submit() {
            const trimmed = newListNameField.text.trim();
            if (trimmed.length === 0) {
                return;
            }
            sidebarModel.addList(trimmed, chosenColor);
            navList.currentIndex = navList.count - 1;
            close();
        }

        contentItem: ColumnLayout {
            spacing: Theme.mediumSpacing

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.mediumSpacing

                Rectangle {
                    implicitWidth: 24
                    implicitHeight: 24
                    radius: 6
                    color: addListDialog.chosenColor
                    border.color: Theme.borderColor
                    border.width: 1

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            newListColorPopup.selectedColor = addListDialog.chosenColor;
                            newListColorPopup.open();
                        }
                    }

                    HoverToolTip {
                        text: qsTr("Choose color")
                        visible: colorHover.hovered
                    }
                    HoverHandler { id: colorHover }
                }

                TextField {
                    id: newListNameField
                    Layout.fillWidth: true
                    placeholderText: qsTr("List name")
                    selectByMouse: true
                    onAccepted: addListDialog.submit()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: Theme.smallSpacing
                spacing: Theme.smallSpacing

                Item { Layout.fillWidth: true }

                Button {
                    text: qsTr("Cancel")
                    onClicked: addListDialog.close()
                }

                Button {
                    text: qsTr("Add")
                    highlighted: true
                    enabled: newListNameField.text.trim().length > 0
                    onClicked: addListDialog.submit()
                }
            }
        }
    }

    ColorPickerPopup {
        id: newListColorPopup
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0
        onColorPicked: newColor => {
            addListDialog.chosenColor = newColor;
        }
    }
}
