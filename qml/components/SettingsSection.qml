import ModernNotes 1.0
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property string title: ""
    default property alias content: column.data

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 28
    radius: Theme.radiusMedium
    color: Theme.raised
    border.width: 1
    border.color: Theme.border

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 14
        spacing: 9

        Text {
            Layout.fillWidth: true
            text: root.title
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            font.weight: Theme.weightMedium
            color: Theme.textMuted
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }
    }
}
