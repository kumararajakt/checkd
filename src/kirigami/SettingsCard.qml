pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigamiaddons.formcard as FormCard

ColumnLayout {
    id: root

    property string title: ""
    default property alias content: formCard.delegates

    Layout.fillWidth: true
    spacing: 0

    FormCard.FormHeader {
        visible: root.title.length > 0
        title: root.title
    }

    FormCard.FormCard {
        id: formCard
    }
}
