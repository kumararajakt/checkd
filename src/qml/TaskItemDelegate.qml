pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

ItemDelegate {
    id: taskItemDelegate

    required property string taskId
    required property string title
    required property string description
    required property string dueDate
    required property string dueTime
    required property bool isCompleted
    required property string repeatRule
    required property string repeatConfig
    required property int index

    readonly property ListView parentView: taskItemDelegate.ListView.view
    readonly property var taskModel: parentView ? parentView.model : null

    property bool expanded: false
    property bool isEditing: false

    signal toggleExpandedRequested(string id)

    function setModelProperty(propName, value) {
        if (taskItemDelegate.taskModel && typeof taskItemDelegate.taskModel.setProperty === "function") {
            taskItemDelegate.taskModel.setProperty(taskItemDelegate.index, propName, value);
        }
    }

    function removeThis() {
        if (taskItemDelegate.taskModel && typeof taskItemDelegate.taskModel.remove === "function") {
            taskItemDelegate.taskModel.remove(taskItemDelegate.index);
        }
    }

    function moveToList(targetListId) {
        if (taskItemDelegate.taskModel && typeof taskItemDelegate.taskModel.moveToList === "function") {
            taskItemDelegate.taskModel.moveToList(taskItemDelegate.index, targetListId);
        }
    }

    function startEditing() {
        isEditing = true;
        editField.text = taskItemDelegate.title;
        Qt.callLater(() => {
            editField.forceActiveFocus();
            editField.selectAll();
        });
    }

    function saveEdit(newText) {
        const trimmed = newText.trim();
        if (trimmed.length > 0) {
            taskItemDelegate.title = trimmed;
            taskItemDelegate.setModelProperty("title", trimmed);
        }
        taskItemDelegate.isEditing = false;
    }

    function isOverdue(dueDateStr, dueTimeStr) {
        if (!dueDateStr || dueDateStr.length === 0) {
            return false;
        }
        const parts = dueDateStr.split("-");
        if (parts.length !== 3) {
            return false;
        }
        const year = parseInt(parts[0], 10);
        const month = parseInt(parts[1], 10) - 1;
        const day = parseInt(parts[2], 10);
        let hours = 23;
        let minutes = 59;
        if (dueTimeStr && dueTimeStr.length > 0) {
            const tParts = dueTimeStr.split(":");
            if (tParts.length >= 2) {
                hours = parseInt(tParts[0], 10);
                minutes = parseInt(tParts[1], 10);
            }
        }
        const dueDateTime = new Date(year, month, day, hours, minutes, 0);
        return dueDateTime.getTime() < Date.now();
    }

    readonly property bool overdueNow: !taskItemDelegate.isCompleted && isOverdue(taskItemDelegate.dueDate, taskItemDelegate.dueTime)

    width: parentView ? parentView.width : implicitWidth
    padding: Theme.mediumSpacing
    leftPadding: Theme.largeSpacing
    rightPadding: Theme.largeSpacing

    background: Rectangle {
        color: taskItemDelegate.expanded
               ? Theme.alternateBg
               : (taskItemDelegate.hovered ? Theme.hoverBg : "transparent")
        Behavior on color {
            ColorAnimation { duration: Theme.shortDuration }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.borderColor
        }
    }

    onClicked: {
        if (!isEditing) {
            taskItemDelegate.toggleExpandedRequested(taskItemDelegate.taskId);
        }
    }

    onDoubleClicked: startEditing()

    contentItem: ColumnLayout {
        spacing: Theme.smallSpacing

        // ── Main Task Row ─────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.mediumSpacing

            CheckBox {
                id: checkBox
                checked: taskItemDelegate.isCompleted
                onToggled: {
                    taskItemDelegate.setModelProperty("isCompleted", checked);
                    if (checked && taskItemDelegate.repeatConfig !== "") {
                        checked = Qt.binding(() => taskItemDelegate.isCompleted);
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.tinySpacing

                Label {
                    visible: !taskItemDelegate.isEditing
                    Layout.fillWidth: true
                    text: taskItemDelegate.title
                    elide: Text.ElideRight
                    font.pixelSize: Theme.bodyFontSize
                    font.strikeout: taskItemDelegate.isCompleted
                    color: taskItemDelegate.isCompleted ? Theme.mutedTextColor : Theme.textColor
                }

                TextField {
                    id: editField
                    visible: taskItemDelegate.isEditing
                    Layout.fillWidth: true
                    text: taskItemDelegate.title
                    selectByMouse: true

                    onAccepted: taskItemDelegate.saveEdit(text)
                    Keys.onEscapePressed: {
                        text = taskItemDelegate.title;
                        taskItemDelegate.isEditing = false;
                    }
                    onActiveFocusChanged: {
                        if (!activeFocus && taskItemDelegate.isEditing) {
                            taskItemDelegate.saveEdit(text);
                        }
                    }
                }

                // Metadata badges row (due date/time + repeat)
                RowLayout {
                    visible: !taskItemDelegate.isEditing && (taskItemDelegate.dueDate !== "" || taskItemDelegate.repeatRule !== "")
                    spacing: Theme.mediumSpacing

                    Label {
                        visible: taskItemDelegate.dueDate !== ""
                        text: taskItemDelegate.dueTime !== ""
                              ? (taskItemDelegate.dueDate + " " + taskItemDelegate.dueTime)
                              : taskItemDelegate.dueDate
                        font.pixelSize: Theme.smallFontSize
                        color: taskItemDelegate.overdueNow ? Theme.dangerColor : Theme.mutedTextColor
                        font.bold: taskItemDelegate.overdueNow
                    }

                    Label {
                        visible: taskItemDelegate.repeatRule !== ""
                        text: "↻ " + taskItemDelegate.repeatRule
                        font.pixelSize: Theme.smallFontSize
                        color: Theme.mutedTextColor
                    }
                }
            }

            ToolButton {
                text: "▸"
                flat: true
                implicitWidth: 26
                implicitHeight: 26
                rotation: taskItemDelegate.expanded ? 90 : 0
                Behavior on rotation {
                    NumberAnimation { duration: Theme.shortDuration; easing.type: Easing.OutCubic }
                }
                onClicked: taskItemDelegate.toggleExpandedRequested(taskItemDelegate.taskId)
            }

            ToolButton {
                text: "✕"
                flat: true
                implicitWidth: 26
                implicitHeight: 26
                opacity: taskItemDelegate.hovered ? 1.0 : 0.45
                ToolTip.text: qsTr("Delete")
                ToolTip.visible: hovered
                onClicked: taskItemDelegate.removeThis()
            }
        }

        // ── Expanded Details ──────────────────────────────────────────────────
        ColumnLayout {
            visible: taskItemDelegate.expanded
            opacity: taskItemDelegate.expanded ? 1.0 : 0.0
            Behavior on opacity {
                NumberAnimation { duration: Theme.shortDuration }
            }
            Layout.fillWidth: true
            Layout.leftMargin: 36
            Layout.topMargin: Theme.smallSpacing
            spacing: Theme.mediumSpacing

            TextArea {
                id: descArea
                Layout.fillWidth: true
                Layout.minimumHeight: 60
                placeholderText: qsTr("Notes…")
                text: taskItemDelegate.description
                wrapMode: TextEdit.Wrap
                selectByMouse: true

                onEditingFinished: {
                    if (text !== taskItemDelegate.description) {
                        taskItemDelegate.setModelProperty("description", text);
                    }
                }
            }

            Flow {
                Layout.fillWidth: true
                spacing: Theme.smallSpacing

                Button {
                    text: taskItemDelegate.dueDate !== ""
                          ? qsTr("Due: %1").arg(taskItemDelegate.dueDate)
                          : qsTr("Set Due Date")
                    onClicked: taskDateTimePopup.openDate(taskItemDelegate.dueDate)
                }

                Button {
                    visible: taskItemDelegate.dueDate !== ""
                    text: qsTr("Clear Date")
                    onClicked: {
                        taskItemDelegate.setModelProperty("dueDate", "");
                        taskItemDelegate.setModelProperty("dueTime", "");
                    }
                }

                Button {
                    visible: taskItemDelegate.dueDate !== ""
                    text: taskItemDelegate.dueTime !== ""
                          ? qsTr("Time: %1").arg(taskItemDelegate.dueTime)
                          : qsTr("Set Time")
                    onClicked: taskDateTimePopup.openTime(taskItemDelegate.dueTime)
                }

                Button {
                    text: taskItemDelegate.repeatRule !== ""
                          ? qsTr("Repeat: %1").arg(taskItemDelegate.repeatRule)
                          : qsTr("Repeat")
                    onClicked: {
                        if (taskItemDelegate.repeatConfig !== "") {
                            try {
                                repeatDialog.loadConfig(JSON.parse(taskItemDelegate.repeatConfig));
                            } catch (e) {}
                        }
                        repeatDialog.open();
                    }
                }

                Button {
                    visible: taskItemDelegate.repeatRule !== ""
                    text: qsTr("Clear Repeat")
                    onClicked: {
                        taskItemDelegate.setModelProperty("repeatRule", "");
                        taskItemDelegate.setModelProperty("repeatConfig", "");
                    }
                }

                Button {
                    text: qsTr("Move to…")
                    onClicked: {
                        moveMenu.rebuild();
                        moveMenu.popup();
                    }
                }
            }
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
            onTriggered: taskItemDelegate.startEditing()
        }

        MenuItem {
            text: taskItemDelegate.isCompleted ? qsTr("Mark Incomplete") : qsTr("Mark Complete")
            onTriggered: taskItemDelegate.setModelProperty("isCompleted", !taskItemDelegate.isCompleted)
        }

        MenuSeparator {}

        MenuItem {
            text: qsTr("Delete")
            onTriggered: taskItemDelegate.removeThis()
        }
    }

    Menu {
        id: moveMenu

        function rebuild() {
            while (count > 0) {
                takeItem(0);
            }
            if (!taskItemDelegate.taskModel || typeof taskItemDelegate.taskModel.otherLists !== "function") {
                return;
            }
            const lists = taskItemDelegate.taskModel.otherLists();
            if (lists.length === 0) {
                const emptyItem = moveItemComp.createObject(moveMenu, {
                    text: qsTr("No other lists"),
                    enabled: false
                });
                moveMenu.addItem(emptyItem);
                return;
            }
            for (let i = 0; i < lists.length; ++i) {
                const entry = lists[i];
                const item = moveItemComp.createObject(moveMenu, {
                    text: entry.name,
                    targetId: entry.id
                });
                moveMenu.addItem(item);
            }
        }

        Component {
            id: moveItemComp
            MenuItem {
                property string targetId: ""
                onTriggered: taskItemDelegate.moveToList(targetId)
            }
        }
    }

    DateTimePickerPopup {
        id: taskDateTimePopup
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0

        onDateAccepted: isoDate => {
            taskItemDelegate.setModelProperty("dueDate", isoDate);
        }

        onTimeAccepted: hhmm => {
            taskItemDelegate.setModelProperty("dueTime", hhmm);
        }
    }

    RepeatDialog {
        id: repeatDialog
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0

        onRepeatSaved: (summary, config) => {
            taskItemDelegate.setModelProperty("repeatRule", summary);
            taskItemDelegate.setModelProperty("repeatConfig", JSON.stringify(config));
        }
    }
}
