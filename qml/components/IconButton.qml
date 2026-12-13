import ModernNotes 1.0
import QtQuick
import QtQuick.Controls

Button {
    id: control

    property string iconName: ""
    property int iconSize: 18
    property int buttonSize: 32
    property int cornerRadius: Theme.radiusSmall
    property color idleColor: Theme.textSecondary
    property color activeColor: Theme.accent
    property bool filled: false

    implicitWidth: buttonSize
    implicitHeight: buttonSize
    padding: 0
    flat: true
    hoverEnabled: true
    focusPolicy: Qt.NoFocus

    background: Rectangle {
        radius: control.cornerRadius
        color: control.checked
               ? Theme.accentSoft
               : control.down
                 ? Theme.pressed
                 : control.hovered ? Theme.hover : "transparent"
        border.width: control.checked ? 1 : 0
        border.color: control.checked ? Theme.accentSoft : "transparent"

        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }

    contentItem: AppIcon {
        name: control.iconName
        size: control.iconSize
        filled: control.filled
        color: control.checked ? control.activeColor
                               : control.hovered ? Theme.text : control.idleColor
        anchors.centerIn: parent
    }

    ToolTip.visible: hovered && text.length > 0
    ToolTip.text: text
    ToolTip.delay: 550
}
