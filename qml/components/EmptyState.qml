import ModernNotes 1.0
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property string iconName: "note"
    property string title: ""
    property string description: ""
    property string actionText: ""
    property string actionIcon: "plus"

    signal actionClicked()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(360, parent.width - 40)
        spacing: Theme.spacingMd

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 64
            height: 64
            radius: 32
            color: Theme.raised
            border.width: 1
            border.color: Theme.border

            AppIcon {
                anchors.centerIn: parent
                name: root.iconName
                size: 26
                color: Theme.textMuted
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.title
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSubtitle
            font.weight: Theme.weightMedium
            color: Theme.text
        }

        Text {
            visible: root.description.length > 0
            Layout.fillWidth: true
            text: root.description
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            color: Theme.textMuted
            lineHeight: 1.6
        }

        ActionButton {
            visible: root.actionText.length > 0
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 4
            text: root.actionText
            iconName: root.actionIcon
            variant: "primary"
            onClicked: root.actionClicked()
        }
    }
}
