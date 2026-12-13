import ModernNotes 1.0
import QtQuick
import QtQuick.Controls

ScrollBar {
    id: control

    policy: ScrollBar.AsNeeded
    minimumSize: 0.08
    padding: 2
    background: null

    contentItem: Rectangle {
        implicitWidth: 6
        implicitHeight: 6
        radius: 3
        color: control.pressed ? Theme.textMuted
                               : control.hovered ? Theme.textFaint
                                                 : Theme.borderStrong
        visible: control.size < 1.0
        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }
}
