pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Dialog {
    id: root

    property string mode: "date" // "date" | "time"
    property date selectedDate: new Date()
    property int selectedHour: 12
    property int selectedMinute: 0

    property int displayMonth: selectedDate.getMonth()
    property int displayYear: selectedDate.getFullYear()

    signal dateAccepted(string isoDate)
    signal timeAccepted(string hhmm)

    function openDate(isoDateStr) {
        mode = "date";
        let d = new Date();
        if (isoDateStr && isoDateStr.length === 10) {
            const parts = isoDateStr.split("-");
            if (parts.length === 3) {
                const parsed = new Date(parseInt(parts[0], 10), parseInt(parts[1], 10) - 1, parseInt(parts[2], 10));
                if (!isNaN(parsed.getTime())) {
                    d = parsed;
                }
            }
        }
        selectedDate = d;
        displayMonth = d.getMonth();
        displayYear = d.getFullYear();
        open();
    }

    function openTime(hhmmStr) {
        mode = "time";
        let h = 12;
        let m = 0;
        if (hhmmStr && hhmmStr.indexOf(":") > 0) {
            const parts = hhmmStr.split(":");
            h = Math.max(0, Math.min(23, parseInt(parts[0], 10) || 0));
            m = Math.max(0, Math.min(59, parseInt(parts[1], 10) || 0));
        }
        selectedHour = h;
        selectedMinute = m;
        hourSpin.value = h;
        minuteSpin.value = m;
        open();
    }

    modal: true
    focus: true
    dim: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    title: mode === "date" ? qsTr("Select Date") : qsTr("Select Time")
    width: 320
    padding: Theme.largeSpacing
    standardButtons: mode === "time" ? (Dialog.Ok | Dialog.Cancel) : Dialog.Cancel

    onAccepted: {
        if (mode === "time") {
            const hStr = String(hourSpin.value).padStart(2, "0");
            const mStr = String(minuteSpin.value).padStart(2, "0");
            timeAccepted(hStr + ":" + mStr);
        }
    }

    contentItem: ColumnLayout {
        spacing: Theme.mediumSpacing

        // ── Date Picker ───────────────────────────────────────────────────────
        ColumnLayout {
            visible: root.mode === "date"
            Layout.fillWidth: true
            spacing: Theme.smallSpacing

            RowLayout {
                Layout.fillWidth: true

                ToolButton {
                    text: "◀"
                    onClicked: {
                        if (root.displayMonth === 0) {
                            root.displayMonth = 11;
                            root.displayYear -= 1;
                        } else {
                            root.displayMonth -= 1;
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    font.bold: true
                    text: Qt.locale().monthName(root.displayMonth, Locale.LongFormat) + " " + root.displayYear
                }

                ToolButton {
                    text: "▶"
                    onClicked: {
                        if (root.displayMonth === 11) {
                            root.displayMonth = 0;
                            root.displayYear += 1;
                        } else {
                            root.displayMonth += 1;
                        }
                    }
                }
            }

            DayOfWeekRow {
                Layout.fillWidth: true
                locale: Qt.locale()
            }

            MonthGrid {
                id: monthGrid
                Layout.fillWidth: true
                month: root.displayMonth
                year: root.displayYear
                locale: Qt.locale()

                delegate: ItemDelegate {
                    id: dayDelegate
                    required property var model
                    padding: 4
                    implicitWidth: 34
                    implicitHeight: 30

                    readonly property bool isSelected:
                        model.date.getFullYear() === root.selectedDate.getFullYear() &&
                        model.date.getMonth() === root.selectedDate.getMonth() &&
                        model.date.getDate() === root.selectedDate.getDate()

                    background: Rectangle {
                        radius: Theme.cornerRadius
                        color: dayDelegate.isSelected
                               ? Theme.accentColor
                               : (dayDelegate.hovered ? Theme.hoverBg : "transparent")
                    }

                    contentItem: Label {
                        text: dayDelegate.model.day
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        opacity: dayDelegate.model.month === monthGrid.month ? 1.0 : 0.4
                        color: dayDelegate.isSelected ? Theme.palette.highlightedText : Theme.textColor
                        font.bold: dayDelegate.model.today
                    }

                    onClicked: {
                        root.selectedDate = model.date;
                        root.dateAccepted(Qt.formatDate(model.date, "yyyy-MM-dd"));
                        root.close();
                    }
                }
            }
        }

        // ── Time Picker ───────────────────────────────────────────────────────
        RowLayout {
            visible: root.mode === "time"
            Layout.alignment: Qt.AlignHCenter
            spacing: Theme.mediumSpacing

            SpinBox {
                id: hourSpin
                from: 0
                to: 23
                value: root.selectedHour
                editable: true
                textFromValue: function(value) { return String(value).padStart(2, "0"); }
            }

            Label {
                text: ":"
                font.bold: true
                font.pixelSize: Theme.headingFontSize
            }

            SpinBox {
                id: minuteSpin
                from: 0
                to: 59
                value: root.selectedMinute
                editable: true
                textFromValue: function(value) { return String(value).padStart(2, "0"); }
            }
        }
    }
}
