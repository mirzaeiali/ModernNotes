import ModernNotes 1.0
import QtQuick
import QtQuick.Controls

TextField {
    id: control

    implicitHeight: 38
    leftPadding: 12
    rightPadding: 12
    color: Theme.text
    placeholderTextColor: Theme.textMuted
    selectionColor: Theme.selection
    selectedTextColor: Theme.selectionText
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontBody
    horizontalAlignment: localization.rtl ? TextInput.AlignRight : TextInput.AlignLeft
    selectByMouse: true

    background: Rectangle {
        radius: Theme.radiusSmall
        color: Theme.input
        border.width: 1
        border.color: control.activeFocus ? Theme.accent : Theme.border
        Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }
    }
}
