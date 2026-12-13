import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card

    required property int noteId
    required property string displayTitle
    required property string preview
    required property string modifiedLabel
    required property string folderName
    required property string folderColor
    required property bool favorite
    required property bool archived
    required property bool trashed
    required property bool hasFolder

    property bool compact: false

    signal exportRequested(int noteId, string format)
    signal moveRequested(int noteId)
    signal deleteForeverRequested(int noteId, string title)
    signal emptyTrashRequested()

    width: ListView.view ? ListView.view.width : 300
    height: compact ? 66 : 120
    radius: Theme.radiusMedium
    color: selected ? Theme.accentFaint
                    : hoverArea.containsMouse ? Theme.cardHover : Theme.card
    border.width: 1
    border.color: selected ? Theme.alpha(Theme.accent, 0.45)
                           : hoverArea.containsMouse ? Theme.borderStrong : Theme.border
    clip: true

    readonly property bool selected: app.editor.noteId === noteId

    Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    Behavior on border.color { ColorAnimation { duration: Theme.durationFast } }

    Rectangle {
        visible: card.selected
        width: 3
        height: parent.height - 20
        radius: 2
        color: Theme.accent
        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: card.compact ? 9 : 14
        anchors.rightMargin: card.compact ? 12 : 14
        anchors.topMargin: card.compact ? 9 : 12
        anchors.bottomMargin: card.compact ? 9 : 12
        spacing: card.compact ? 3 : 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                Layout.fillWidth: true
                text: card.displayTitle
                font.family: Theme.fontFamily
                font.pixelSize: card.compact ? Theme.fontBody : Theme.fontBodyLarge
                font.weight: Theme.weightMedium
                color: card.trashed ? Theme.textMuted : Theme.text
                elide: Text.ElideRight
                maximumLineCount: 1
                horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
            }

            AppIcon {
                visible: card.archived
                name: "archive"
                size: 14
                color: Theme.textFaint
            }

            AppIcon {
                visible: card.favorite
                name: "star"
                filled: true
                size: 14
                color: Theme.accent
            }
        }

        Text {
            Layout.fillWidth: true
            visible: card.preview.length > 0
            text: card.preview
            font.family: Theme.fontFamily
            font.pixelSize: card.compact ? Theme.fontCaption : Theme.fontSmall
            color: Theme.textMuted
            wrapMode: Text.Wrap
            maximumLineCount: card.compact ? 1 : 2
            elide: Text.ElideRight
            lineHeight: 1.55
            horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Rectangle {
                visible: card.hasFolder && card.folderName.length > 0
                implicitWidth: folderLabel.implicitWidth + 19
                implicitHeight: 20
                radius: Theme.radiusPill
                color: Theme.raised
                border.width: 1
                border.color: Theme.border

                RowLayout {
                    anchors.centerIn: parent
                    spacing: 5
                    layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                    Rectangle {
                        width: 6
                        height: 6
                        radius: 3
                        color: card.folderColor
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Text {
                        id: folderLabel
                        text: card.folderName
                        font.family: Theme.fontFamily
                        font.pixelSize: 10
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: card.modifiedLabel
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                color: Theme.textFaint
                elide: Text.ElideLeft
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    IconButton {
        id: moreButton
        visible: hoverArea.containsMouse || noteMenu.visible
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 7
        anchors.topMargin: 7
        iconName: "more"
        text: qsTrId("Note options")
        buttonSize: 24
        iconSize: 14
        onClicked: noteMenu.popup(moreButton)
    }

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        z: -1
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        onClicked: function(mouse) {
            if (mouse.button === Qt.RightButton)
                noteMenu.popup();
            else
                app.openNote(card.noteId);
        }
    }

    ThemedMenu {
        id: noteMenu

        StyledMenuItem {
            text: qsTrId("Open")
            iconName: "note"
            onTriggered: app.openNote(card.noteId)
        }

        StyledMenuItem {
            text: card.favorite ? qsTrId("Remove from favorites") : qsTrId("Add to favorites")
            iconName: "star"
            onTriggered: app.toggleFavorite(card.noteId)
        }

        StyledMenuItem {
            text: card.archived ? qsTrId("Unarchive") : qsTrId("Archive")
            iconName: "archive"
            onTriggered: app.toggleArchive(card.noteId)
        }

        StyledMenuItem {
            text: qsTrId("Move to folder…")
            iconName: "folder"
            onTriggered: card.moveRequested(card.noteId)
        }

        ThemedMenu {
            title: qsTrId("Export")

            StyledMenuItem {
                text: qsTrId("Plain text (TXT)")
                iconName: "text"
                onTriggered: card.exportRequested(card.noteId, "txt")
            }
            StyledMenuItem {
                text: qsTrId("Markdown")
                iconName: "text"
                onTriggered: card.exportRequested(card.noteId, "md")
            }
            StyledMenuItem {
                text: "PDF"
                iconName: "text"
                onTriggered: card.exportRequested(card.noteId, "pdf")
            }
        }

        StyledMenuItem {
            text: card.trashed ? qsTrId("Restore from trash") : qsTrId("Move to trash")
            iconName: card.trashed ? "restore" : "trash"
            destructive: !card.trashed
            onTriggered: {
                if (card.trashed)
                    app.restoreNote(card.noteId);
                else
                    app.trashNote(card.noteId);
            }
        }

        StyledMenuItem {
            visible: card.trashed
            text: qsTrId("Delete forever")
            iconName: "trash"
            destructive: true
            onTriggered: card.deleteForeverRequested(card.noteId, card.displayTitle)
        }

        StyledMenuItem {
            visible: app.currentFilter === "trash" && app.trashCount > 0
            text: qsTrId("Empty trash")
            iconName: "trash"
            destructive: true
            onTriggered: card.emptyTrashRequested()
        }
    }
}
