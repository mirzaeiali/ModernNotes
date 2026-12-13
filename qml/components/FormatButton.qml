import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control

    property string label: ""
    property string iconName: ""
    property string tooltip: ""
    property bool active: checked
    property bool fontBold: false
    property bool fontItalic: false
    property bool fontUnderline: false
    property bool fontStrikeout: false

    implicitWidth: Math.max(28, contentRow.implicitWidth + 14)
    implicitHeight: 28
    padding: 0
    hoverEnabled: true
    focusPolicy: Qt.NoFocus

    background: Rectangle {
        radius: 7
        color: control.checked
               ? Theme.accentSoft
               : control.down ? Theme.pressed
                              : control.hovered ? Theme.hover : "transparent"
        border.width: control.checked ? 1 : 0
        border.color: Theme.alpha(Theme.accent, 0.4)
        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }

    contentItem: Item {
        implicitWidth: contentRow.implicitWidth
        implicitHeight: 18

        RowLayout {
            id: contentRow
            anchors.centerIn: parent
            spacing: 4

            AppIcon {
                visible: control.iconName.length > 0
                name: control.iconName
                size: 15
                color: control.checked ? Theme.accent : Theme.textSecondary
            }

            Text {
                visible: control.label.length > 0
                text: control.label
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontBody
                font.weight: control.fontBold ? Theme.weightBold : Theme.weightMedium
                font.italic: control.fontItalic
                font.underline: control.fontUnderline
                font.strikeout: control.fontStrikeout
                color: control.checked ? Theme.accent
                                       : control.hovered ? Theme.text : Theme.textSecondary
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    ToolTip.visible: hovered && tooltip.length > 0
    ToolTip.text: tooltip
    ToolTip.delay: 450
}
