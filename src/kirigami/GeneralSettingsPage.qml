pragma ComponentBehavior: Bound

import QtQuick
import org.kde.kirigamiaddons.formcard as FormCard

FormCard.FormCardPage {
    id: root

    title: qsTr("General")

    ApplicationSettingsCard {}

    GoogleSyncSettingsCard {}
}
