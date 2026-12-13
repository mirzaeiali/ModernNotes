import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

MenuItem {
    id: control

    property string iconName: ""
    property bool destructive: false
    property bool accentText: false
    property string shortcutText: ""

    implicitHeight: 36
    leftPadding: 12
    rightPadding: 12

    contentItem: RowLayout {
        spacing: 9
        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

        AppIcon {
            visible: control.iconName.length > 0
            name: control.iconName
            size: 16
            color: control.destructive ? Theme.destructive
                                       : control.accentText ? Theme.accent
                                                            : Theme.textMuted
            Layout.alignment: Qt.AlignVCenter
        }

        Text {
            text: control.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            font.weight: Theme.weightRegular
            color: control.enabled
                   ? (control.destructive ? Theme.destructive
                                          : control.accentText ? Theme.accent : Theme.text)
                   : Theme.textFaint
            verticalAlignment: Text.AlignVCenter
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            elide: Text.ElideRight
        }

        Text {
            visible: control.shortcutText.length > 0
            text: control.shortcutText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontCaption
            color: Theme.textFaint
        }
    }

    background: Rectangle {
        anchors.fill: parent
        anchors.margins: 3
        radius: 7
        color: control.highlighted && control.enabled ? Theme.hover : "transparent"
    }
}
