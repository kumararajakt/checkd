pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import org.checkd.qt

Dialog {
    id: root

    modal: true
    focus: true
    dim: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    title: qsTr("Settings")
    width: 520
    height: 380
    padding: Theme.largeSpacing
    standardButtons: Dialog.Close

    contentItem: GeneralSettingsTab {}
}
