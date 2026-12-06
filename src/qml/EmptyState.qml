pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.checkd.qt

Item {
    id: root

    property string iconText: ""
    property string text: ""
    property string explanation: ""
    property string actionText: ""
    property bool showAction: actionText.length > 0

    signal actionTriggered()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.largeSpacing * 4, 380)
        spacing: Theme.mediumSpacing

        Label {
            visible: root.iconText.length > 0
            Layout.alignment: Qt.AlignHCenter
            text: root.iconText
            font.pixelSize: 32
            color: Theme.mutedTextColor
        }

        Label {
            visible: root.text.length > 0
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: root.text
            font.pixelSize: Theme.titleFontSize
            font.weight: Font.DemiBold
            color: Theme.textColor
        }

        Label {
            visible: root.explanation.length > 0
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: root.explanation
            font.pixelSize: Theme.bodyFontSize
            color: Theme.mutedTextColor
        }

        Button {
            visible: root.showAction
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.smallSpacing
            text: root.actionText
            onClicked: root.actionTriggered()
        }
    }
}
