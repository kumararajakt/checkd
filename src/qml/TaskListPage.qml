pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Page {
    id: root

    property int selectedListIndex: -1
    property int listsCount: 0
    property var selectedList: null
    property bool showAddTask: false
    property bool completedExpanded: false
    property string expandedTaskId: ""
    property bool sidebarVisible: true

    signal createListRequested()
    signal showSidebarRequested()

    onSelectedListIndexChanged: {
        root.completedExpanded = false;
        root.expandedTaskId = "";
    }

    onShowAddTaskChanged: {
        if (root.showAddTask) {
            addTaskField.forceActiveFocus();
        }
    }

    function focusNewTask() {
        if (root.listsCount > 0 && root.selectedListIndex >= 0) {
            root.showAddTask = true;
            addTaskField.forceActiveFocus();
        }
    }

    background: Rectangle {
        color: Theme.baseBg
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.largeSpacing
            anchors.rightMargin: Theme.mediumSpacing
            spacing: Theme.mediumSpacing

            ToolButton {
                id: showSidebarBtn
                visible: !root.sidebarVisible
                icon.name: "go-next-symbolic"
                icon.color: Theme.textColor
                display: AbstractButton.IconOnly
                onClicked: root.showSidebarRequested()

                HoverToolTip {
                    text: qsTr("Show Sidebar")
                    visible: showSidebarBtn.hovered && !showSidebarBtn.pressed
                }
            }

            Rectangle {
                visible: root.selectedList !== null
                implicitWidth: 10
                implicitHeight: 10
                radius: 3
                color: (root.selectedList && root.selectedList.modelColor) ? root.selectedList.modelColor : "#3b82f6"
            }

            Label {
                Layout.fillWidth: true
                text: root.selectedList ? root.selectedList.label : qsTr("CheckD")
                font.pixelSize: Theme.headingFontSize
                font.bold: true
                elide: Text.ElideRight
            }

            ToolButton {
                id: addTaskBtn
                icon.name: "list-add-symbolic"
                icon.color: enabled ? Theme.textColor : Theme.mutedTextColor
                display: AbstractButton.IconOnly
                enabled: root.listsCount > 0 && root.selectedListIndex >= 0
                checkable: true
                checked: root.showAddTask
                onClicked: root.showAddTask = checked

                HoverToolTip {
                    text: qsTr("Add Task")
                    visible: addTaskBtn.hovered && !addTaskBtn.pressed
                }
            }
        }
    }

    // ── Empty States ──────────────────────────────────────────────────────────
    EmptyState {
        anchors.fill: parent
        visible: root.listsCount === 0
        text: qsTr("Create a new list")
        explanation: qsTr("Get started by adding your first list in the sidebar.")
        actionText: qsTr("Create a new list")
        onActionTriggered: root.createListRequested()
    }

    EmptyState {
        anchors.fill: parent
        visible: root.listsCount > 0 && root.selectedListIndex < 0
        text: qsTr("Select a list")
        explanation: qsTr("Choose a list from the sidebar to view its tasks.")
    }

    // ── Models ────────────────────────────────────────────────────────────────
    TaskListModel {
        id: taskModel
        listId: root.selectedList ? root.selectedList.id : ""
    }

    TaskFilterProxyModel {
        id: activeTasksModel
        sourceTaskListModel: taskModel
        filterCompleted: false
    }

    TaskFilterProxyModel {
        id: completedTasksModel
        sourceTaskListModel: taskModel
        filterCompleted: true
    }

    // ── Main Content ──────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        visible: root.listsCount > 0 && root.selectedListIndex >= 0

        // Collapsible Add Task Bar
        Rectangle {
            Layout.fillWidth: true
            clip: true
            visible: implicitHeight > 0
            implicitHeight: root.showAddTask ? addTaskField.implicitHeight + Theme.mediumSpacing * 2 : 0
            opacity: root.showAddTask ? 1.0 : 0.0
            color: Theme.alternateBg

            Behavior on implicitHeight {
                NumberAnimation { duration: Theme.shortDuration; easing.type: Easing.OutCubic }
            }
            Behavior on opacity {
                NumberAnimation { duration: Theme.shortDuration }
            }

            ActionTextField {
                id: addTaskField
                anchors.fill: parent
                anchors.margins: Theme.mediumSpacing
                placeholderText: qsTr("New task…")
                showSubmitButton: true

                onCleared: {
                    root.showAddTask = false;
                }

                onAccepted: text => {
                    const trimmed = text.trim();
                    if (trimmed.length > 0) {
                        taskModel.addTask(trimmed);
                        addTaskField.clear();
                    }
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: Theme.borderColor
            }
        }

        // Active Tasks
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: activeTaskList
                anchors.fill: parent
                clip: true
                model: activeTasksModel

                add: Transition {
                    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.shortDuration }
                }
                remove: Transition {
                    NumberAnimation { property: "opacity"; to: 0; duration: Theme.shortDuration }
                }
                displaced: Transition {
                    NumberAnimation { properties: "y"; duration: Theme.shortDuration; easing.type: Easing.OutCubic }
                }

                delegate: TaskItemDelegate {
                    expanded: taskId === root.expandedTaskId
                    onToggleExpandedRequested: id => {
                        root.expandedTaskId = (root.expandedTaskId === id) ? "" : id;
                    }
                }

                BusyIndicator {
                    anchors.centerIn: parent
                    running: taskModel.busy
                    visible: running
                }

                EmptyState {
                    anchors.fill: parent
                    visible: taskModel.count === 0 && !taskModel.busy
                    text: qsTr("No tasks")
                    explanation: qsTr("Add your first task to this list.")
                    actionText: qsTr("Add Task")
                    onActionTriggered: root.focusNewTask()
                }

                EmptyState {
                    anchors.fill: parent
                    visible: taskModel.count > 0 && activeTasksModel.count === 0 && !taskModel.busy
                    text: qsTr("All tasks completed")
                    explanation: qsTr("Completed tasks are shown below.")
                }
            }
        }

        // Completed Tasks Section
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            visible: completedTasksModel.count > 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Theme.borderColor
            }

            ItemDelegate {
                Layout.fillWidth: true
                leftPadding: Theme.largeSpacing
                rightPadding: Theme.largeSpacing
                topPadding: Theme.smallSpacing
                bottomPadding: Theme.smallSpacing

                contentItem: RowLayout {
                    spacing: Theme.smallSpacing

                    Label {
                        text: "▸"
                        color: Theme.mutedTextColor
                        rotation: root.completedExpanded ? 90 : 0
                        Behavior on rotation {
                            NumberAnimation { duration: Theme.shortDuration; easing.type: Easing.OutCubic }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Completed (%1)").arg(completedTasksModel.count)
                        font.bold: true
                        color: Theme.mutedTextColor
                    }
                }

                onClicked: root.completedExpanded = !root.completedExpanded
            }

            ListView {
                Layout.fillWidth: true
                visible: Layout.preferredHeight > 0
                clip: true
                Layout.preferredHeight: root.completedExpanded ? Math.min(220, Math.max(contentHeight, 1)) : 0
                model: completedTasksModel

                Behavior on Layout.preferredHeight {
                    NumberAnimation { duration: Theme.mediumDuration; easing.type: Easing.OutCubic }
                }

                add: Transition {
                    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.shortDuration }
                }
                remove: Transition {
                    NumberAnimation { property: "opacity"; to: 0; duration: Theme.shortDuration }
                }
                displaced: Transition {
                    NumberAnimation { properties: "y"; duration: Theme.shortDuration; easing.type: Easing.OutCubic }
                }

                delegate: TaskItemDelegate {
                    expanded: taskId === root.expandedTaskId
                    onToggleExpandedRequested: id => {
                        root.expandedTaskId = (root.expandedTaskId === id) ? "" : id;
                    }
                }
            }
        }
    }
}
