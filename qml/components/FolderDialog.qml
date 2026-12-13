import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    property string titleText: qsTrId("New folder")
    property string initialName: ""
    property string initialColor: "#ffa430"
    property string confirmText: qsTrId("Save")
    property string nameError: ""

    readonly property string folderName: nameField.text.trim()
    readonly property string selectedColor: selected
    property string selected: "#ffa430"

    readonly property var palette: [
        "#ffa430", "#f14d4c", "#e05fb0", "#9a6bff",
        "#4f8cff", "#2acc8a", "#3fb7c9", "#8a8f98"
    ]

    width: Math.min(440, Overlay.overlay ? Overlay.overlay.width - 48 : 390)
    padding: 22
    modal: true
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    focus: true

    Overlay.modal: Rectangle { color: Theme.scrim }

    function openWith(name, color) {
        control.initialName = name || "";
        control.selected = (color && color.length > 0) ? color : "#ffa430";
        control.nameError = "";
        control.open();
    }

    onOpened: {
        nameField.text = control.initialName;
        nameField.forceActiveFocus();
        nameField.selectAll();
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
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 4
            text: qsTrId("Folder name")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        AppTextField {
            id: nameField
            Layout.fillWidth: true
            placeholderText: qsTrId("For example, ideas")
            maximumLength: 60
            onAccepted: {
                if (control.folderName.length > 0)
                    control.accept();
            }
            onTextChanged: control.nameError = ""
        }

        Text {
            Layout.fillWidth: true
            visible: control.nameError.length > 0
            text: control.nameError
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.destructive
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        Text {
            Layout.fillWidth: true
            Layout.topMargin: 10
            text: qsTrId("Folder color")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2
            spacing: 9

            Repeater {
                model: control.palette

                delegate: Rectangle {
                    required property string modelData

                    width: 26
                    height: 26
                    radius: 13
                    color: modelData
                    border.width: control.selectedColor === modelData ? 2 : 0
                    border.color: Theme.text
                    scale: swatchArea.containsMouse ? 1.08 : 1.0
                    Behavior on scale { NumberAnimation { duration: Theme.durationFast } }

                    MouseArea {
                        id: swatchArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: control.selected = modelData
                    }
                }
            }

            Item { Layout.fillWidth: true }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 14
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
                enabled: control.folderName.length > 0
                onClicked: control.accept()
            }
        }
    }
}
