import ModernNotes 1.0
import QtQuick
import QtQuick.Controls

Switch {
    id: control

    spacing: 10
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontBody
    hoverEnabled: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? Theme.text : Theme.textFaint
        verticalAlignment: Text.AlignVCenter
        rightPadding: control.spacing
        elide: Text.ElideRight
    }

    indicator: Rectangle {
        implicitWidth: 42
        implicitHeight: 24
        x: control.text ? control.width - width - control.rightPadding : control.leftPadding
        y: parent.height / 2 - height / 2
        radius: height / 2
        color: control.checked ? Theme.accent : Theme.input
        border.width: 1
        border.color: control.checked ? Theme.accent : Theme.border
        Behavior on color { ColorAnimation { duration: Theme.durationBase } }

        Rectangle {
            width: 18
            height: 18
            radius: 9
            y: 2
            x: control.checked ? parent.width - width - 3 : 3
            color: control.checked ? Theme.accentForeground : Theme.textMuted
            Behavior on x { NumberAnimation { duration: Theme.durationBase; easing.type: Easing.OutCubic } }
        }
    }
}
