import ModernNotes 1.0
import QtQuick
import QtQuick.Controls

Menu {
    id: control

    padding: 6
    overlap: 2

    background: Rectangle {
        implicitWidth: 212
        color: Theme.popover
        radius: Theme.radiusMedium
        border.width: 1
        border.color: Theme.borderStrong
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: Theme.durationFast }
        NumberAnimation { property: "scale"; from: 0.97; to: 1.0; duration: Theme.durationFast; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: Theme.durationFast }
    }
}
