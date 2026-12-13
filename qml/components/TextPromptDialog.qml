import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    property string titleText: qsTrId("New name")
    property string label: ""
    property string placeholderText: ""
    property string initialText: ""
    property string confirmText: qsTrId("Confirm")
    property int maximumLength: 80
    property bool allowEmpty: false
    property string errorText: ""

    readonly property string value: field.text
    readonly property bool valid: control.allowEmpty || field.text.trim().length > 0

    width: Math.min(430, Overlay.overlay ? Overlay.overlay.width - 48 : 380)
    padding: 22
    modal: true
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    focus: true

    Overlay.modal: Rectangle { color: Theme.scrim }

    onOpened: {
        field.text = control.initialText;
        field.forceActiveFocus();
        field.selectAll();
    }

    background: Rectangle {
        color: Theme.popover
        radius: Theme.radiusLarge
        border.width: 1
        border.color: Theme.borderStrong
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacingSm

        Text {
            Layout.fillWidth: true
            text: control.titleText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSubtitle
            font.weight: Theme.weightSemiBold
            color: Theme.text
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 4
            visible: control.label.length > 0
            text: control.label
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        AppTextField {
            id: field
            Layout.fillWidth: true
            Layout.topMargin: 2
            placeholderText: control.placeholderText
            maximumLength: control.maximumLength
            onAccepted: {
                if (control.valid)
                    control.accept();
            }
            onTextChanged: control.errorText = ""
        }

        Text {
            Layout.fillWidth: true
            visible: control.errorText.length > 0
            text: control.errorText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.destructive
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 10
            spacing: Theme.spacingSm
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Item { Layout.fillWidth: true }

            ActionButton {
                text: qsTrId("Cancel")
                variant: "ghost"
                onClicked: control.reject()
            }

            ActionButton {
                text: control.confirmText
                variant: "primary"
                enabled: control.valid
                onClicked: control.accept()
            }
        }
    }
}
