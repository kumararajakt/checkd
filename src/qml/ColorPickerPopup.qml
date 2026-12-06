pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import org.checkd.qt

Dialog {
    id: root

    property string selectedColor: "#3b82f6"
    signal colorPicked(string color)

    readonly property var presetColors: [
        "#3b82f6", // Blue
        "#ef4444", // Red
        "#22c55e", // Green
        "#eab308", // Yellow
        "#f97316", // Orange
        "#ec4899", // Pink
        "#8b5cf6", // Purple
        "#14b8a6", // Teal
        "#64748b", // Slate
        "#1e293b"  // Dark charcoal
    ]

    modal: true
    focus: true
    dim: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: 260
    padding: Theme.largeSpacing
    title: qsTr("List color")

    ColorDialog {
        id: nativeColorDialog
        title: qsTr("Select Custom Color")
        selectedColor: root.selectedColor
        onAccepted: {
            root.selectedColor = selectedColor.toString();
            root.colorPicked(root.selectedColor);
            root.close();
        }
    }

    contentItem: ColumnLayout {
        spacing: Theme.largeSpacing

        GridLayout {
            columns: 5
            columnSpacing: 10
            rowSpacing: 10
            Layout.alignment: Qt.AlignHCenter

            Repeater {
                model: root.presetColors

                delegate: Item {
                    id: swatchItem
                    required property string modelData
                    required property int index

                    implicitWidth: 32
                    implicitHeight: 32

                    readonly property bool isSelected: root.selectedColor.toLowerCase() === swatchItem.modelData.toLowerCase()

                    Rectangle {
                        anchors.fill: parent
                        radius: width / 2
                        color: "transparent"
                        border.color: swatchItem.isSelected ? Theme.textColor : "transparent"
                        border.width: 2
                        visible: swatchItem.isSelected
                    }

                    Rectangle {
                        anchors.centerIn: parent
                        width: swatchItem.isSelected ? 24 : 28
                        height: width
                        radius: width / 2
                        color: swatchItem.modelData
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.selectedColor = swatchItem.modelData;
                            root.colorPicked(swatchItem.modelData);
                            root.close();
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: qsTr("Custom")
                color: Theme.mutedTextColor
                font.pixelSize: Theme.bodyFontSize
                Layout.fillWidth: true
            }

            Rectangle {
                implicitWidth: 26
                implicitHeight: 26
                radius: 4
                color: root.selectedColor
                border.color: Theme.borderColor
                border.width: 1

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        nativeColorDialog.selectedColor = root.selectedColor;
                        nativeColorDialog.open();
                    }
                }
            }
        }
    }
}
