import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control

    property string iconName: "note"
    property string label: ""
    property int count: -1
    property bool active: false
    property bool compact: false
    property bool danger: false
    property int iconSize: 18

    implicitHeight: 40
    implicitWidth: 200
    Layout.fillWidth: true
    padding: 0
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    checkable: false

    background: Rectangle {
        radius: Theme.radiusSmall
        color: control.active
               ? Theme.accentSoft
               : control.down
                 ? Theme.pressed
                 : control.hovered ? Theme.hover : "transparent"

        Rectangle {
            visible: control.active
            width: 3
            height: 17
            radius: 2
            color: Theme.accent
            anchors.right: parent.right
            anchors.rightMargin: 3
            anchors.verticalCenter: parent.verticalCenter
        }

        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }

    contentItem: RowLayout {
        spacing: control.compact ? 0 : 10
        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

        Item {
            Layout.fillWidth: control.compact
            Layout.preferredWidth: 0
        }

        AppIcon {
            name: control.iconName
            size: control.compact ? 20 : control.iconSize
            color: control.danger ? Theme.destructive
                                  : control.active ? Theme.accent
                                                   : control.hovered ? Theme.text : Theme.textSecondary
            Layout.alignment: Qt.AlignVCenter
        }

        Text {
            visible: !control.compact
            text: control.label
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            font.weight: control.active ? Theme.weightMedium : Theme.weightRegular
            color: control.danger ? Theme.destructive
                                  : control.active ? Theme.text : Theme.textSecondary
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        Item {
            visible: !control.compact
            Layout.fillWidth: true
            Layout.preferredWidth: 0
        }

        Text {
            visible: !control.compact && control.count >= 0
            text: localization.integer(control.count)
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontCaption
            color: control.active ? Theme.accent : Theme.textFaint
            verticalAlignment: Text.AlignVCenter
        }

        Item {
            Layout.fillWidth: control.compact
            Layout.preferredWidth: 0
        }
    }

    ToolTip.visible: control.compact && control.hovered && control.label.length > 0
    ToolTip.text: control.label
    ToolTip.delay: 400
}
