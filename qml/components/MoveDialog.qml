import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    property int pendingNoteId: -1
    property int selectedFolderId: -1

    signal folderChosen(int folderId)

    width: Math.min(430, Overlay.overlay ? Overlay.overlay.width - 48 : 380)
    padding: 22
    modal: true
    anchors.centerIn: Overlay.overlay
    closePolicy: Popup.CloseOnEscape
    focus: true

    function openFor(noteId, currentFolderId) {
        control.pendingNoteId = noteId;
        control.selectedFolderId = currentFolderId === undefined ? -1 : currentFolderId;
        control.open();
    }

    Overlay.modal: Rectangle { color: Theme.scrim }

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
            text: qsTrId("Move note")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSubtitle
            font.weight: Theme.weightSemiBold
            color: Theme.text
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        Text {
            Layout.fillWidth: true
            text: qsTrId("Choose a destination folder.")
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            color: Theme.textMuted
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        Item {
            Layout.fillWidth: true
            Layout.topMargin: 6
            Layout.preferredHeight: Math.min(290, folderColumn.implicitHeight + 4)

            ColumnLayout {
                id: folderColumn
                width: parent.width
                spacing: 3

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 38
                    radius: Theme.radiusSmall
                    color: control.selectedFolderId === -1 ? Theme.accentSoft
                                                           : noneRow.containsMouse ? Theme.hover : "transparent"

                    RowLayout {
                        anchors.fill: parent
                        anchors.rightMargin: 10
                        anchors.leftMargin: 10
                        spacing: 9
                        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                        AppIcon {
                            name: "note"
                            size: 15
                            color: Theme.textMuted
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTrId("No folder")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontBody
                            color: Theme.text
                        }

                        AppIcon {
                            visible: control.selectedFolderId === -1
                            name: "check"
                            size: 15
                            color: Theme.accent
                        }
                    }

                    MouseArea {
                        id: noneRow
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: control.selectedFolderId = -1
                    }
                }

                Repeater {
                    model: app.folders

                    delegate: Rectangle {
                        required property int folderId
                        required property string name
                        required property string folderColor

                        Layout.fillWidth: true
                        implicitHeight: 38
                        radius: Theme.radiusSmall
                        color: control.selectedFolderId === folderId ? Theme.accentSoft
                                                                     : folderRow.containsMouse ? Theme.hover : "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.rightMargin: 10
                            anchors.leftMargin: 10
                            spacing: 9
                            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                            Rectangle {
                                width: 9
                                height: 9
                                radius: 5
                                color: folderColor
                                Layout.alignment: Qt.AlignVCenter
                            }

                            Text {
                                Layout.fillWidth: true
                                text: name
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontBody
                                color: Theme.text
                                elide: Text.ElideRight
                            }

                            AppIcon {
                                visible: control.selectedFolderId === folderId
                                name: "check"
                                size: 15
                                color: Theme.accent
                            }
                        }

                        MouseArea {
                            id: folderRow
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: control.selectedFolderId = folderId
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 12
            spacing: Theme.spacingSm
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Item { Layout.fillWidth: true }

            ActionButton {
                text: qsTrId("Cancel")
                variant: "ghost"
                onClicked: control.reject()
            }

            ActionButton {
                text: qsTrId("Move")
                variant: "primary"
                onClicked: {
                    control.folderChosen(control.selectedFolderId);
                    control.accept();
                }
            }
        }
    }
}
