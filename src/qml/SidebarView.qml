pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Page {
    id: sidebarView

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
        sidebarHeader.showAddList = true;
        addListField.forceActiveFocus();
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
        color: Theme.alternateBg
    }

    header: ToolBar {
        id: sidebarHeader
        property bool showAddList: false

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.mediumSpacing
            anchors.rightMargin: Theme.mediumSpacing
            spacing: Theme.smallSpacing

            ActionTextField {
                id: addListField
                visible: sidebarHeader.showAddList
                Layout.fillWidth: true
                placeholderText: qsTr("New List")
                showSubmitButton: true

                onVisibleChanged: {
                    if (visible) {
                        forceActiveFocus();
                    }
                }

                onCleared: {
                    sidebarHeader.showAddList = false;
                }

                onAccepted: text => {
                    const trimmed = text.trim();
                    if (trimmed.length > 0) {
                        sidebarModel.addList(trimmed);
                        addListField.clear();
                        navList.currentIndex = navList.count - 1;
                        sidebarHeader.showAddList = false;
                    }
                }
            }

            ToolButton {
                visible: !sidebarHeader.showAddList
                Layout.fillWidth: true
                text: qsTr("+ Add List")
                onClicked: sidebarView.focusNewList()
            }
        }
    }

    ListView {
        id: navList
        anchors.fill: parent
        clip: true
        currentIndex: -1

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
        visible: SyncManager.available && SyncManager.signedIn
        height: visible ? implicitHeight : 0

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.smallSpacing
            anchors.rightMargin: Theme.smallSpacing
            spacing: Theme.smallSpacing

            ToolButton {
                Layout.fillWidth: true
                text: SyncManager.syncing ? qsTr("Syncing…") : qsTr("Sync with Google")
                enabled: !SyncManager.syncing
                ToolTip.text: SyncManager.syncing ? qsTr("Syncing…") : qsTr("Sync with Google")
                ToolTip.visible: hovered
                onClicked: SyncManager.sync()
            }
        }
    }
}
