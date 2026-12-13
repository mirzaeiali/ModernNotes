import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    property string titleText: qsTrId("Confirm")
    property string message: ""
    property string confirmText: qsTrId("Confirm")
    property string cancelText: qsTrId("Cancel")
    property bool destructive: false

    width: Math.min(430, Overlay.overlay ? Overlay.overlay.width - 48 : 380)
    padding: 22
    modal: true
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    focus: true

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        color: Theme.popover
        radius: Theme.radiusLarge
        border.width: 1
        border.color: Theme.borderStrong
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacingMd

        Text {
            Layout.fillWidth: true
            text: control.titleText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSubtitle
            font.weight: Theme.weightSemiBold
            color: Theme.text
            wrapMode: Text.WordWrap
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        Text {
            Layout.fillWidth: true
            visible: control.message.length > 0
            text: control.message
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontBody
            color: Theme.textMuted
            wrapMode: Text.WordWrap
            lineHeight: 1.7
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 8
            spacing: Theme.spacingSm
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Item { Layout.fillWidth: true }

            ActionButton {
                text: control.cancelText
                variant: "ghost"
                onClicked: control.reject()
            }

            ActionButton {
                text: control.confirmText
                variant: control.destructive ? "destructive" : "primary"
                onClicked: control.accept()
            }
        }
    }
}
