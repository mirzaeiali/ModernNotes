import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    width: Math.min(460, Overlay.overlay ? Overlay.overlay.width - 48 : 400)
    padding: 22
    modal: true
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    focus: true

    readonly property var shortcuts: [
        { keys: "Ctrl + N", label: qsTrId("New note") },
        { keys: "Ctrl + S", label: qsTrId("Save now") },
        { keys: "Ctrl + F", label: qsTrId("Search") },
        { keys: "Ctrl + Z", label: qsTrId("Undo") },
        { keys: "Ctrl + Shift + Z", label: qsTrId("Redo") },
        { keys: "Ctrl + B", label: qsTrId("Bold") },
        { keys: "Ctrl + I", label: qsTrId("Italic") },
        { keys: "Ctrl + U", label: qsTrId("Underline") }
    ]

    Overlay.modal: Rectangle { color: Theme.scrim }

    background: Rectangle {
        color: Theme.popover
        radius: Theme.radiusLarge
        border.width: 1
        border.color: Theme.borderStrong
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacingSm

        RowLayout {
            Layout.fillWidth: true
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                Layout.fillWidth: true
                text: qsTrId("Shortcuts")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontTitle
                font.weight: Theme.weightSemiBold
                color: Theme.text
            }

            IconButton {
                iconName: "close"
                text: qsTrId("Close")
                buttonSize: 30
                onClicked: control.reject()
            }
        }

        Repeater {
            model: control.shortcuts

            delegate: RowLayout {
                required property var modelData

                Layout.fillWidth: true
                Layout.topMargin: 3
                spacing: 10
                layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                Text {
                    Layout.fillWidth: true
                    text: modelData.label
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontBody
                    color: Theme.textSecondary
                }

                Rectangle {
                    implicitWidth: keyLabel.implicitWidth + 16
                    implicitHeight: 25
                    radius: 6
                    color: Theme.raised
                    border.width: 1
                    border.color: Theme.border

                    Text {
                        id: keyLabel
                        anchors.centerIn: parent
                        text: modelData.keys
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textMuted
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 12
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Item { Layout.fillWidth: true }

            ActionButton {
                text: qsTrId("Close")
                variant: "ghost"
                onClicked: control.reject()
            }
        }
    }
}
