pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Popup {
    id: root

    modal: true
    focus: true
    dim: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: 300
    padding: Theme.largeSpacing

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.35)
    }

    background: Rectangle {
        radius: 16
        color: Theme.baseBg
        border.color: Theme.borderColor
        border.width: 1
    }

    contentItem: ColumnLayout {
        spacing: Theme.mediumSpacing

        // Top-left circular close button
        RowLayout {
            Layout.fillWidth: true

            AbstractButton {
                id: closeBtn
                implicitWidth: 26
                implicitHeight: 26
                hoverEnabled: true

                background: Rectangle {
                    radius: width / 2
                    color: closeBtn.hovered ? Theme.hoverBg : "transparent"
                    border.color: Theme.borderColor
                    border.width: 1
                }

                contentItem: Label {
                    text: "✕"
                    font.pixelSize: 11
                    color: Theme.textColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                onClicked: root.close()
            }

            Item { Layout.fillWidth: true }
        }

        // App Icon
        Image {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.smallSpacing
            source: "qrc:/icons/com.kumar.checkd.png"
            sourceSize.width: 84
            sourceSize.height: 84
            width: 84
            height: 84
            fillMode: Image.PreserveAspectFit
            smooth: true
        }

        // App Name
        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.smallSpacing
            text: qsTr("CheckD")
            font.pixelSize: 22
            font.bold: true
            color: Theme.textColor
        }

        // Description
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.mediumSpacing
            Layout.rightMargin: Theme.mediumSpacing
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("A fast, lightweight, offline-first desktop task and todo manager.")
            font.pixelSize: Theme.bodyFontSize
            color: Theme.mutedTextColor
        }

        // Website Link
        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.mediumSpacing
            Layout.bottomMargin: Theme.mediumSpacing
            text: "https://github.com/kumararajakt/checkd"
            font.pixelSize: Theme.bodyFontSize
            font.underline: true
            color: "#1a73e8"

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: Qt.openUrlExternally("https://github.com/kumararajakt/checkd")
            }
        }
    }
}
