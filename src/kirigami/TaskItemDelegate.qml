pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.dateandtime as DateTime

QQC2.ItemDelegate {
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

    function setModelProperty(propName: string, value: var) {
        if (taskItemDelegate.taskModel && typeof taskItemDelegate.taskModel.setProperty === "function") {
            taskItemDelegate.taskModel.setProperty(taskItemDelegate.index, propName, value);
        }
    }

    function removeThis() {
        if (taskItemDelegate.taskModel && typeof taskItemDelegate.taskModel.remove === "function") {
            taskItemDelegate.taskModel.remove(taskItemDelegate.index);
        }
    }

    function moveToList(targetListId: string) {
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

    function saveEdit(newText: string) {
        newText = newText.trim();
        if (newText.length > 0) {
            taskItemDelegate.title = newText;
            taskItemDelegate.setModelProperty("title", newText);
        }
        taskItemDelegate.isEditing = false;
    }

    function isOverdue(dueDateStr: string, dueTimeStr: string): bool {
        if (!dueDateStr || dueDateStr.length === 0) {
            return false;
        }
        let parts = dueDateStr.split("-");
        if (parts.length !== 3) {
            return false;
        }
        let year = parseInt(parts[0], 10);
        let month = parseInt(parts[1], 10) - 1;
        let day = parseInt(parts[2], 10);
        let hours = 23;
        let minutes = 59;
        if (dueTimeStr && dueTimeStr.length > 0) {
            let tParts = dueTimeStr.split(":");
            if (tParts.length >= 2) {
                hours = parseInt(tParts[0], 10);
                minutes = parseInt(tParts[1], 10);
            }
        }
        let dueDateTime = new Date(year, month, day, hours, minutes, 0);
        return dueDateTime.getTime() < Date.now();
    }

    function getRepeatDueInfo(): var {
        let cfg = null;
        if (taskItemDelegate.repeatConfig && taskItemDelegate.repeatConfig.length > 0) {
            try {
                cfg = JSON.parse(taskItemDelegate.repeatConfig);
            } catch (e) {
                cfg = null;
            }
        }

        let startDateStr = (cfg && cfg.startDate) ? cfg.startDate : (taskItemDelegate.dueDate !== "" ? taskItemDelegate.dueDate : Qt.formatDate(new Date(), "yyyy-MM-dd"));
        let timeStr = (cfg && cfg.time) ? cfg.time : taskItemDelegate.dueTime;

        if (!timeStr && taskItemDelegate.repeatRule) {
            let match = taskItemDelegate.repeatRule.match(/\bat\s+(\d{1,2}:\d{2})/i);
            if (match && match[1]) {
                timeStr = match[1];
            }
        }

        let parts = startDateStr.split("-");
        let y = parts.length === 3 ? parseInt(parts[0], 10) : new Date().getFullYear();
        let m = parts.length === 3 ? parseInt(parts[1], 10) - 1 : new Date().getMonth();
        let d = parts.length === 3 ? parseInt(parts[2], 10) : new Date().getDate();
        let h = 23;
        let min = 59;
        if (timeStr && timeStr.length > 0) {
            let tParts = timeStr.split(":");
            if (tParts.length >= 2) {
                h = parseInt(tParts[0], 10);
                min = parseInt(tParts[1], 10);
            }
        }

        let startDt = new Date(y, m, d, h, min, 0, 0);
        let firstDue = new Date(startDt.getTime());

        if (cfg && cfg.type === "week" && Array.isArray(cfg.days) && cfg.days.length > 0) {
            for (let offset = 0; offset < 7; ++offset) {
                let testDate = new Date(startDt.getFullYear(), startDt.getMonth(), startDt.getDate() + offset, h, min, 0, 0);
                if (cfg.days.indexOf(testDate.getDay()) !== -1) {
                    firstDue = testDate;
                    break;
                }
            }
        }

        let firstDueFormattedDate = Qt.formatDate(firstDue, "yyyy-MM-dd");
        let displayText = timeStr !== "" ? (firstDueFormattedDate + "  " + timeStr) : firstDueFormattedDate;
        let overdue = !taskItemDelegate.isCompleted && (firstDue.getTime() < Date.now());

        return {
            date: firstDueFormattedDate,
            time: timeStr,
            text: displayText,
            isOverdue: overdue
        };
    }

    function formatDueLabel(dateStr: string, timeStr: string): string {
        if (!dateStr || dateStr.length === 0) {
            return "";
        }
        let parts = dateStr.split("-");
        if (parts.length !== 3) {
            return timeStr !== "" ? (dateStr + "  " + timeStr) : dateStr;
        }
        let y = parseInt(parts[0], 10);
        let m = parseInt(parts[1], 10) - 1;
        let d = parseInt(parts[2], 10);

        let targetDate = new Date(y, m, d, 0, 0, 0, 0);
        let nowDate = new Date();
        let today = new Date(nowDate.getFullYear(), nowDate.getMonth(), nowDate.getDate(), 0, 0, 0, 0);

        let msPerDay = 24 * 60 * 60 * 1000;
        let diffDays = Math.round((targetDate.getTime() - today.getTime()) / msPerDay);

        let dateLabel = "";
        if (diffDays === 0) {
            dateLabel = qsTr("Today");
        } else if (diffDays === 1) {
            dateLabel = qsTr("Tomorrow");
        } else if (diffDays === -1) {
            dateLabel = qsTr("Yesterday");
        } else if (diffDays < -1) {
            let daysAgo = Math.abs(diffDays);
            if (daysAgo < 7) {
                dateLabel = qsTr("%1 days ago").arg(daysAgo);
            } else if (daysAgo < 14) {
                dateLabel = qsTr("1 week ago");
            } else {
                let weeksAgo = Math.floor(daysAgo / 7);
                dateLabel = qsTr("%1 weeks ago").arg(weeksAgo);
            }
        } else {
            dateLabel = Qt.formatDate(targetDate, "ddd, MMM d");
        }

        if (timeStr && timeStr.length > 0) {
            return dateLabel + ", " + timeStr;
        }
        return dateLabel;
    }

    function advanceToNextOccurrence() {
        let cfg = null;
        if (taskItemDelegate.repeatConfig && taskItemDelegate.repeatConfig.length > 0) {
            try {
                cfg = JSON.parse(taskItemDelegate.repeatConfig);
            } catch (e) {
                cfg = null;
            }
        }
        let dueInfo = taskItemDelegate.getRepeatDueInfo();
        let curDueDate = dueInfo.date;
        let timeStr = dueInfo.time;

        let parts = curDueDate.split("-");
        let y = parseInt(parts[0], 10);
        let m = parseInt(parts[1], 10) - 1;
        let d = parseInt(parts[2], 10);
        let cur = new Date(y, m, d);

        let nextDate = new Date(cur.getTime());
        let interval = (cfg && cfg.interval) ? cfg.interval : 1;

        if (cfg && cfg.type === "day") {
            nextDate.setDate(nextDate.getDate() + interval);
        } else if (cfg && cfg.type === "week") {
            if (Array.isArray(cfg.days) && cfg.days.length > 0) {
                let found = false;
                for (let offset = 1; offset <= 7 * interval; ++offset) {
                    let test = new Date(cur.getFullYear(), cur.getMonth(), cur.getDate() + offset);
                    if (cfg.days.indexOf(test.getDay()) !== -1) {
                        nextDate = test;
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    nextDate.setDate(nextDate.getDate() + (7 * interval));
                }
            } else {
                nextDate.setDate(nextDate.getDate() + (7 * interval));
            }
        } else if (cfg && cfg.type === "month") {
            nextDate.setMonth(nextDate.getMonth() + interval);
        } else if (cfg && cfg.type === "year") {
            nextDate.setFullYear(nextDate.getFullYear() + interval);
        } else {
            nextDate.setDate(nextDate.getDate() + 1);
        }

        let formattedNextDate = Qt.formatDate(nextDate, "yyyy-MM-dd");
        if (cfg) {
            cfg.startDate = formattedNextDate;
            let cfgStr = JSON.stringify(cfg);
            taskItemDelegate.repeatConfig = cfgStr;
            taskItemDelegate.setModelProperty("repeatConfig", cfgStr);
        }
        taskItemDelegate.dueDate = formattedNextDate;
        taskItemDelegate.setModelProperty("dueDate", formattedNextDate);
        taskItemDelegate.setModelProperty("isCompleted", false);
        checkBox.checked = false;
    }

    width: parentView ? parentView.width : implicitWidth

    onClicked: {
        if (!isEditing) {
            toggleExpandedRequested(taskId);
        }
    }

    onDoubleClicked: startEditing()

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        // ── Main Header Row ─────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.CheckBox {
                id: checkBox
                checked: taskItemDelegate.isCompleted
                onToggled: {
                    if (checked && taskItemDelegate.repeatRule !== "") {
                        taskItemDelegate.advanceToNextOccurrence();
                    } else {
                        taskItemDelegate.isCompleted = checked;
                        taskItemDelegate.setModelProperty("isCompleted", checked);
                    }
                }
            }

            Kirigami.Icon {
                id: arrowIcon
                implicitWidth: Kirigami.Units.iconSizes.small
                implicitHeight: Kirigami.Units.iconSizes.small
                source: "go-next"
                rotation: taskItemDelegate.expanded ? 90 : 0
                opacity: 0.7

                Behavior on rotation {
                    NumberAnimation {
                        duration: Kirigami.Units.shortDuration
                    }
                }
            }

            QQC2.Label {
                visible: !taskItemDelegate.isEditing
                text: taskItemDelegate.title
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.strikeout: taskItemDelegate.isCompleted
                font.italic: taskItemDelegate.isCompleted
                opacity: taskItemDelegate.isCompleted ? 0.6 : 1.0
            }



            QQC2.TextField {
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
        }

        RowLayout {
            id: chipsRow
            visible: !taskItemDelegate.isCompleted && !taskItemDelegate.isEditing && !taskItemDelegate.expanded && (taskItemDelegate.dueDate !== "" || taskItemDelegate.repeatRule !== "")
            Layout.leftMargin: checkBox.width + arrowIcon.width + Kirigami.Units.smallSpacing * 2
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Chip {
                id: dueChip

                readonly property var repeatDueInfo: taskItemDelegate.repeatRule !== "" ? taskItemDelegate.getRepeatDueInfo() : null
                readonly property bool isOverdue: !taskItemDelegate.isCompleted && (repeatDueInfo ? Boolean(repeatDueInfo.isOverdue) : taskItemDelegate.isOverdue(taskItemDelegate.dueDate, taskItemDelegate.dueTime))

                text: {
                    if (taskItemDelegate.repeatRule !== "" && repeatDueInfo) {
                        return taskItemDelegate.formatDueLabel(repeatDueInfo.date, repeatDueInfo.time);
                    } else if (taskItemDelegate.dueDate !== "") {
                        return taskItemDelegate.formatDueLabel(taskItemDelegate.dueDate, taskItemDelegate.dueTime);
                    }
                    return "";
                }

                icon.name: taskItemDelegate.repeatRule !== "" ? "media-playlist-repeat" : "view-calendar"
                icon.color: isOverdue ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                labelItem.color: isOverdue ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor

                interactive: false

                QQC2.ToolTip.text: taskItemDelegate.repeatRule !== "" ? taskItemDelegate.repeatRule : ""
                QQC2.ToolTip.visible: taskItemDelegate.repeatRule !== "" && dueChipHover.hovered

                HoverHandler {
                    id: dueChipHover
                }

                background: Rectangle {
                    radius: Kirigami.Units.cornerRadius
                    color: dueChip.isOverdue ? Kirigami.Theme.negativeBackgroundColor : "transparent"
                    border.color: dueChip.isOverdue ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.alternateBackgroundColor
                    border.width: 1
                }
            }
        }

        // ── Accordion Description Content ───────────────────────────────
        ColumnLayout {
            id: descContainer
            visible: taskItemDelegate.expanded
            Layout.fillWidth: true
            Layout.leftMargin: checkBox.width + arrowIcon.width + Kirigami.Units.smallSpacing * 2
            Layout.rightMargin: Kirigami.Units.smallSpacing
            Layout.bottomMargin: Kirigami.Units.smallSpacing
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Separator {}

            RowLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.Button {
                    id: dueDateButton
                    icon.name: "view-calendar"
                    text: taskItemDelegate.dueDate !== "" ? qsTr("Due: %1").arg(taskItemDelegate.dueDate) : qsTr("Set Due Date")
                    onClicked: {
                        datePopupLoader.active = true;
                        let popup = datePopupLoader.item as DateTime.DatePopup;
                        if (popup) {
                            if (taskItemDelegate.dueDate !== "") {
                                popup.value = new Date(taskItemDelegate.dueDate);
                            } else {
                                popup.value = new Date();
                            }
                            popup.open();
                        }
                    }
                }

                QQC2.Button {
                    id: dueTimeButton
                    visible: taskItemDelegate.dueDate !== ""
                    icon.name: "preferences-system-time"
                    text: taskItemDelegate.dueTime !== "" ? taskItemDelegate.dueTime : qsTr("Set Time")
                    onClicked: {
                        timePopupLoader.active = true;
                        let popup = timePopupLoader.item as DateTime.TimePopup;
                        if (popup) {
                            let now = new Date();
                            if (taskItemDelegate.dueTime !== "") {
                                let parts = taskItemDelegate.dueTime.split(":");
                                if (parts.length >= 2) {
                                    now.setHours(parseInt(parts[0], 10), parseInt(parts[1], 10), 0);
                                }
                            }
                            popup.value = now;
                            popup.open();
                        }
                    }
                }

                QQC2.ToolButton {
                    visible: taskItemDelegate.dueDate !== "" && taskItemDelegate.dueTime !== ""
                    icon.name: "edit-clear"
                    flat: true
                    QQC2.ToolTip.text: qsTr("Clear Time")
                    QQC2.ToolTip.visible: hovered
                    onClicked: {
                        taskItemDelegate.dueTime = "";
                        taskItemDelegate.setModelProperty("dueTime", "");
                    }
                }

                QQC2.ToolButton {
                    visible: taskItemDelegate.dueDate !== ""
                    icon.name: "edit-delete"
                    flat: true
                    QQC2.ToolTip.text: qsTr("Clear Due Date")
                    QQC2.ToolTip.visible: hovered
                    onClicked: {
                        taskItemDelegate.dueDate = "";
                        taskItemDelegate.dueTime = "";
                        taskItemDelegate.setModelProperty("dueDate", "");
                        taskItemDelegate.setModelProperty("dueTime", "");
                    }
                }
            }

            Kirigami.Separator {}

            QQC2.TextArea {
                id: descTextArea
                Layout.fillWidth: true
                text: taskItemDelegate.description
                placeholderText: qsTr("Add description…")
                wrapMode: TextEdit.WordWrap
                selectByMouse: true

                onEditingFinished: {
                    taskItemDelegate.setModelProperty("description", text);
                }
            }


            RowLayout {
                spacing: Kirigami.Units.smallSpacing

                QQC2.Button {
                    id: repeatBtn
                    text: taskItemDelegate.repeatRule !== "" ? taskItemDelegate.repeatRule : qsTr("Repeat")
                    icon.name: "media-playlist-repeat"
                    onClicked: {
                        repeatDialogLoader.active = true;
                        let dlg = repeatDialogLoader.item as RepeatDialog;
                        if (dlg) {
                            if (taskItemDelegate.repeatConfig && taskItemDelegate.repeatConfig.length > 0) {
                                try {
                                    dlg.loadConfig(JSON.parse(taskItemDelegate.repeatConfig));
                                } catch (e) {}
                            }
                            dlg.open();
                        }
                    }
                }

                QQC2.ToolButton {
                    visible: taskItemDelegate.repeatRule !== ""
                    icon.name: "edit-clear"
                    flat: true
                    QQC2.ToolTip.text: qsTr("Clear Repeat")
                    QQC2.ToolTip.visible: hovered
                    onClicked: {
                        taskItemDelegate.repeatRule = "";
                        taskItemDelegate.repeatConfig = "";
                        taskItemDelegate.setModelProperty("repeatRule", "");
                        taskItemDelegate.setModelProperty("repeatConfig", "");
                    }
                }
            }
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: {
            contextMenuLoader.active = false;
            contextMenuLoader.active = true;
            let menu = contextMenuLoader.item as QQC2.Menu;
            if (menu) {
                menu.popup();
            }
        }
    }

    Loader {
        id: contextMenuLoader
        active: false
        sourceComponent: QQC2.Menu {
            id: taskMenu

            property var otherLists: []

            Component.onCompleted: {
                if (taskItemDelegate.taskModel && typeof taskItemDelegate.taskModel.otherLists === "function") {
                    otherLists = taskItemDelegate.taskModel.otherLists();
                }
            }

            QQC2.MenuItem {
                text: qsTr("Edit")
                icon.name: "document-edit"
                onTriggered: taskItemDelegate.startEditing()
            }

            QQC2.Menu {
                id: moveMenu
                title: qsTr("Move to List")
                icon.name: "edit-move"
                visible: taskMenu.otherLists && taskMenu.otherLists.length > 0

                Instantiator {
                    model: taskMenu.otherLists
                    delegate: QQC2.MenuItem {
                        required property var modelData
                        text: modelData ? (modelData.name || "") : ""
                        icon.name: "folder"
                        onTriggered: {
                            if (modelData && modelData.id) {
                                taskItemDelegate.moveToList(modelData.id);
                            }
                        }
                    }
                    onObjectAdded: (index, object) => moveMenu.insertItem(index, object)
                    onObjectRemoved: (index, object) => moveMenu.removeItem(object)
                }
            }

            QQC2.MenuItem {
                text: qsTr("Delete")
                icon.name: "edit-delete"
                onTriggered: taskItemDelegate.removeThis()
            }
        }
    }

    Loader {
        id: datePopupLoader
        active: false
        sourceComponent: DateTime.DatePopup {
            parent: QQC2.Overlay.overlay
            x: parent ? Math.round((parent.width - width) / 2) : 0
            y: parent ? Math.round((parent.height - height) / 2) : 0
            autoAccept: true
            onAccepted: {
                let d = value;
                let formatted = Qt.formatDate(d, "yyyy-MM-dd");
                taskItemDelegate.dueDate = formatted;
                taskItemDelegate.setModelProperty("dueDate", formatted);
                close();
            }
        }
    }

    Loader {
        id: timePopupLoader
        active: false
        sourceComponent: DateTime.TimePopup {
            parent: QQC2.Overlay.overlay
            x: parent ? Math.round((parent.width - width) / 2) : 0
            y: parent ? Math.round((parent.height - height) / 2) : 0
            onAccepted: {
                let t = value;
                let formattedTime = Qt.formatTime(t, "hh:mm");
                taskItemDelegate.dueTime = formattedTime;
                taskItemDelegate.setModelProperty("dueTime", formattedTime);
            }
        }
    }

    Loader {
        id: repeatDialogLoader
        active: false
        sourceComponent: RepeatDialog {
            parent: QQC2.Overlay.overlay
            x: parent ? Math.round((parent.width - width) / 2) : 0
            y: parent ? Math.round((parent.height - height) / 2) : 0
            onRepeatSaved: (summary, config) => {
                taskItemDelegate.repeatRule = summary;
                let cfgStr = JSON.stringify(config);
                taskItemDelegate.repeatConfig = cfgStr;
                taskItemDelegate.setModelProperty("repeatRule", summary);
                taskItemDelegate.setModelProperty("repeatConfig", cfgStr);
                if (config && config.startDate) {
                    taskItemDelegate.dueDate = config.startDate;
                    taskItemDelegate.setModelProperty("dueDate", config.startDate);
                }
                if (config && config.time) {
                    taskItemDelegate.dueTime = config.time;
                    taskItemDelegate.setModelProperty("dueTime", config.time);
                }
            }
        }
    }
}
