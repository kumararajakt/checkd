pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Dialog {
    id: root

    property int dayInterval: 1
    property int weekInterval: 1
    property var selectedDays: [new Date().getDay()]
    property int monthInterval: 1
    property string monthType: "day" // "day" | "the"
    property int monthDay: new Date().getDate()
    property int monthOrdinalIndex: 0
    property int monthWeekdayIndex: new Date().getDay()
    property int yearInterval: 1
    property string repeatTime: "12:00"
    property string startDate: Qt.formatDate(new Date(), "yyyy-MM-dd")
    property string endType: "never" // "never" | "on" | "after"
    property string endDate: Qt.formatDate(new Date(), "yyyy-MM-dd")
    property int endOccurrences: 1

    signal repeatSaved(string summary, var config)

    function loadConfig(config) {
        if (!config) {
            return;
        }
        if (config.type === "day") {
            tabBar.currentIndex = 0;
            if (config.interval !== undefined) root.dayInterval = config.interval;
        } else if (config.type === "week") {
            tabBar.currentIndex = 1;
            if (config.interval !== undefined) root.weekInterval = config.interval;
            if (config.days !== undefined) root.selectedDays = config.days;
        } else if (config.type === "month") {
            tabBar.currentIndex = 2;
            if (config.interval !== undefined) root.monthInterval = config.interval;
            if (config.monthType !== undefined) root.monthType = config.monthType;
            if (config.day !== undefined) root.monthDay = config.day;
        } else if (config.type === "year") {
            tabBar.currentIndex = 3;
            if (config.interval !== undefined) root.yearInterval = config.interval;
        }
        if (config.time !== undefined) root.repeatTime = config.time;
        if (config.startDate !== undefined) root.startDate = config.startDate;
        if (config.endType !== undefined) root.endType = config.endType;
        if (config.endDate !== undefined) root.endDate = config.endDate;
        if (config.endOccurrences !== undefined) root.endOccurrences = config.endOccurrences;
    }

    modal: true
    focus: true
    dim: true
    closePolicy: Popup.CloseOnEscape
    title: qsTr("Repeat")
    width: 420
    padding: Theme.largeSpacing

    contentItem: ColumnLayout {
        spacing: Theme.mediumSpacing

        TabBar {
            id: tabBar
            Layout.fillWidth: true

            TabButton { text: qsTr("Day") }
            TabButton { text: qsTr("Week") }
            TabButton { text: qsTr("Month") }
            TabButton { text: qsTr("Year") }
        }

        StackLayout {
            Layout.fillWidth: true
            currentIndex: tabBar.currentIndex

            // ── Day ───────────────────────────────────────────────────────────
            RowLayout {
                spacing: Theme.mediumSpacing
                Label { text: qsTr("Every") }
                SpinBox {
                    id: daySpinBox
                    from: 1; to: 365
                    value: root.dayInterval
                    onValueChanged: root.dayInterval = value
                }
                Label { text: daySpinBox.value === 1 ? qsTr("day") : qsTr("days") }
                Item { Layout.fillWidth: true }
            }

            // ── Week ──────────────────────────────────────────────────────────
            ColumnLayout {
                spacing: Theme.mediumSpacing

                RowLayout {
                    spacing: Theme.mediumSpacing
                    Label { text: qsTr("Every") }
                    SpinBox {
                        id: weekSpinBox
                        from: 1; to: 52
                        value: root.weekInterval
                        onValueChanged: root.weekInterval = value
                    }
                    Label { text: weekSpinBox.value === 1 ? qsTr("week") : qsTr("weeks") }
                    Item { Layout.fillWidth: true }
                }

                RowLayout {
                    spacing: Theme.smallSpacing
                    Repeater {
                        model: [
                            { label: qsTr("S"), day: 0 },
                            { label: qsTr("M"), day: 1 },
                            { label: qsTr("T"), day: 2 },
                            { label: qsTr("W"), day: 3 },
                            { label: qsTr("T"), day: 4 },
                            { label: qsTr("F"), day: 5 },
                            { label: qsTr("S"), day: 6 }
                        ]

                        delegate: Button {
                            id: dayBtn
                            required property var modelData
                            readonly property bool active: root.selectedDays.indexOf(modelData.day) >= 0

                            implicitWidth: 34
                            implicitHeight: 30
                            text: modelData.label
                            checkable: true
                            checked: active

                            onClicked: {
                                let arr = root.selectedDays.slice();
                                const idx = arr.indexOf(modelData.day);
                                if (idx >= 0) {
                                    if (arr.length > 1) arr.splice(idx, 1);
                                } else {
                                    arr.push(modelData.day);
                                }
                                root.selectedDays = arr;
                            }
                        }
                    }
                }
            }

            // ── Month ─────────────────────────────────────────────────────────
            ColumnLayout {
                spacing: Theme.mediumSpacing

                RowLayout {
                    spacing: Theme.mediumSpacing
                    Label { text: qsTr("Every") }
                    SpinBox {
                        id: monthSpinBox
                        from: 1; to: 120
                        value: root.monthInterval
                        onValueChanged: root.monthInterval = value
                    }
                    Label { text: monthSpinBox.value === 1 ? qsTr("month") : qsTr("months") }
                    Item { Layout.fillWidth: true }
                }

                RowLayout {
                    spacing: Theme.mediumSpacing
                    RadioButton {
                        text: qsTr("On day")
                        checked: root.monthType === "day"
                        onClicked: root.monthType = "day"
                    }
                    SpinBox {
                        id: monthDaySpin
                        enabled: root.monthType === "day"
                        from: 1; to: 31
                        value: root.monthDay
                        onValueChanged: root.monthDay = value
                    }
                }

                RowLayout {
                    spacing: Theme.mediumSpacing
                    RadioButton {
                        text: qsTr("On the")
                        checked: root.monthType === "the"
                        onClicked: root.monthType = "the"
                    }
                    ComboBox {
                        id: monthOrdinalCombo
                        enabled: root.monthType === "the"
                        model: [qsTr("first"), qsTr("second"), qsTr("third"), qsTr("fourth"), qsTr("last")]
                        currentIndex: root.monthOrdinalIndex
                        onCurrentIndexChanged: root.monthOrdinalIndex = currentIndex
                    }
                    ComboBox {
                        id: monthWeekdayCombo
                        enabled: root.monthType === "the"
                        model: [qsTr("Sunday"), qsTr("Monday"), qsTr("Tuesday"), qsTr("Wednesday"), qsTr("Thursday"), qsTr("Friday"), qsTr("Saturday")]
                        currentIndex: root.monthWeekdayIndex
                        onCurrentIndexChanged: root.monthWeekdayIndex = currentIndex
                    }
                }
            }

            // ── Year ──────────────────────────────────────────────────────────
            RowLayout {
                spacing: Theme.mediumSpacing
                Label { text: qsTr("Every") }
                SpinBox {
                    id: yearSpinBox
                    from: 1; to: 100
                    value: root.yearInterval
                    onValueChanged: root.yearInterval = value
                }
                Label { text: yearSpinBox.value === 1 ? qsTr("year") : qsTr("years") }
                Item { Layout.fillWidth: true }
            }
        }

        MenuSeparator { Layout.fillWidth: true }

        // ── Time & Start Date ─────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.mediumSpacing

            Label { text: qsTr("Starts:") }
            Button {
                text: root.startDate
                onClicked: pickerPopup.openDateFor("start", root.startDate)
            }

            Item { Layout.fillWidth: true }

            Label { text: qsTr("Time:") }
            Button {
                text: root.repeatTime !== "" ? root.repeatTime : qsTr("Set")
                onClicked: pickerPopup.openTime(root.repeatTime)
            }
        }

        // ── Ends ──────────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.smallSpacing

            Label { text: qsTr("Ends:") }
            ComboBox {
                id: endCombo
                model: [qsTr("Never"), qsTr("On date"), qsTr("After occurrences")]
                currentIndex: root.endType === "on" ? 1 : (root.endType === "after" ? 2 : 0)
                onCurrentIndexChanged: {
                    root.endType = currentIndex === 1 ? "on" : (currentIndex === 2 ? "after" : "never");
                }
            }

            Button {
                visible: root.endType === "on"
                text: root.endDate
                onClicked: pickerPopup.openDateFor("end", root.endDate)
            }

            SpinBox {
                visible: root.endType === "after"
                from: 1; to: 999
                value: root.endOccurrences
                onValueChanged: root.endOccurrences = value
            }
        }

        // ── Footer Buttons ────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.smallSpacing

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Cancel")
                onClicked: root.close()
            }

            Button {
                text: qsTr("Save")
                highlighted: true
                onClicked: {
                    let config = {
                        time: root.repeatTime,
                        startDate: root.startDate,
                        endType: root.endType
                    };
                    if (root.endType === "on") config.endDate = root.endDate;
                    else if (root.endType === "after") config.endOccurrences = root.endOccurrences;

                    let summary = "";
                    if (tabBar.currentIndex === 0) {
                        config.type = "day";
                        config.interval = daySpinBox.value;
                        summary = daySpinBox.value === 1 ? qsTr("Daily") : qsTr("Every %1 days").arg(daySpinBox.value);
                    } else if (tabBar.currentIndex === 1) {
                        config.type = "week";
                        config.interval = weekSpinBox.value;
                        config.days = root.selectedDays;
                        summary = weekSpinBox.value === 1 ? qsTr("Weekly") : qsTr("Every %1 weeks").arg(weekSpinBox.value);
                    } else if (tabBar.currentIndex === 2) {
                        config.type = "month";
                        config.interval = monthSpinBox.value;
                        config.monthType = root.monthType;
                        if (root.monthType === "day") {
                            config.day = root.monthDay;
                            summary = monthSpinBox.value === 1
                                      ? qsTr("Monthly on day %1").arg(root.monthDay)
                                      : qsTr("Every %1 months on day %2").arg(monthSpinBox.value).arg(root.monthDay);
                        } else {
                            config.ordinal = monthOrdinalCombo.currentText;
                            config.weekday = monthWeekdayCombo.currentText;
                            summary = monthSpinBox.value === 1
                                      ? qsTr("Monthly on the %1 %2").arg(config.ordinal).arg(config.weekday)
                                      : qsTr("Every %1 months on the %2 %3").arg(monthSpinBox.value).arg(config.ordinal).arg(config.weekday);
                        }
                    } else {
                        config.type = "year";
                        config.interval = yearSpinBox.value;
                        summary = yearSpinBox.value === 1 ? qsTr("Yearly") : qsTr("Every %1 years").arg(yearSpinBox.value);
                    }

                    if (root.repeatTime !== "") {
                        summary += " " + qsTr("at %1").arg(root.repeatTime);
                    }

                    root.repeatSaved(summary, config);
                    root.close();
                }
            }
        }
    }

    DateTimePickerPopup {
        id: pickerPopup
        property string targetField: "start"
        parent: Overlay.overlay
        x: parent ? Math.round((parent.width - width) / 2) : 0
        y: parent ? Math.round((parent.height - height) / 2) : 0

        function openDateFor(field, isoDate) {
            targetField = field;
            openDate(isoDate);
        }

        onDateAccepted: isoDate => {
            if (targetField === "start") root.startDate = isoDate;
            else root.endDate = isoDate;
        }

        onTimeAccepted: hhmm => {
            root.repeatTime = hhmm;
        }
    }
}
