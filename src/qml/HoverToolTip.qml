pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

ToolTip {
    id: tip

    delay: 500
    timeout: 4000

    onAboutToShow: {
        if (!tip.parent) {
            return;
        }
        const pos = tip.parent.mapToItem(null, 0, 0);
        const tipHeight = Math.max(tip.implicitHeight, tip.height, 28);
        const tipWidth = Math.max(tip.implicitWidth, tip.width, 40);
        tip.x = Math.round((tip.parent.width - tipWidth) / 2);
        if (pos.y < tipHeight + 16) {
            tip.y = tip.parent.height + 6;
        } else {
            tip.y = -tipHeight - 6;
        }
    }
}
