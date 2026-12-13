import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool mobile: false

    signal newNoteRequested()
    signal exportRequested(int noteId, string format)
    signal moveRequested(int noteId)
    signal deleteForeverRequested(int noteId, string title)
    signal emptyTrashRequested()
    signal openDrawerRequested()
    signal importRequested()

    color: Theme.backgroundElevated
    border.width: 0

    function focusSearch() {
        searchField.forceActiveFocus();
        searchField.selectAll();
    }

    function sortLabel() {
        switch (app.sortKey) {
        case 1: return qsTrId("Oldest edited");
        case 2: return qsTrId("Newest created");
        case 3: return qsTrId("Oldest created");
        case 4: return qsTrId("Title");
        default: return qsTrId("Last edited");
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.rightMargin: 14
        anchors.leftMargin: 14
        anchors.topMargin: 16
        anchors.bottomMargin: 8
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            IconButton {
                visible: root.mobile
                iconName: "hamburger"
                text: qsTrId("Sidebar")
                buttonSize: 32
                onClicked: root.openDrawerRequested()
            }

            ColumnLayout {
                spacing: 1
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter

                Text {
                    text: app.filterTitle
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontTitle
                    font.weight: Theme.weightSemiBold
                    color: Theme.text
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Text {
                    Layout.fillWidth: true
                    text: app.searchText.length > 0
                          ? qsTrId("%1 results").arg(localization.integer(app.notes.count))
                          : qsTrId("%1 notes").arg(localization.integer(app.notes.count))
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontCaption
                    color: Theme.textMuted
                    horizontalAlignment: localization.rtl ? Text.AlignRight : Text.AlignLeft
                }
            }

            ActionButton {
                visible: app.currentFilter === "trash" && app.trashCount > 0
                text: qsTrId("Empty")
                iconName: "trash"
                variant: "destructive"
                compact: true
                onClicked: root.emptyTrashRequested()
            }

            IconButton {
                iconName: "plus"
                text: qsTrId("New note")
                buttonSize: 34
                iconSize: 18
                checked: true
                onClicked: root.newNoteRequested()
            }
        }

        // Search ---------------------------------------------------------
        Item {
            Layout.fillWidth: true
            height: 38

            AppTextField {
                id: searchField
                anchors.fill: parent
                leftPadding: 34
                rightPadding: 36
                placeholderText: qsTrId("Search notes…")
                text: app.searchText
                onTextEdited: app.setSearch(text)
            }

            AppIcon {
                name: "search"
                size: 16
                color: Theme.textMuted
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
            }

            IconButton {
                visible: searchField.text.length > 0
                iconName: "close"
                text: qsTrId("Clear search")
                buttonSize: 26
                iconSize: 13
                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.verticalCenter: parent.verticalCenter
                onClicked: {
                    searchField.text = "";
                    app.setSearch("");
                    searchField.forceActiveFocus();
                }
            }
        }

        // Sort / view controls -------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Button {
                id: sortButton
                text: root.sortLabel()
                implicitHeight: 28
                implicitWidth: sortRow.implicitWidth + 20
                padding: 0
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                onClicked: sortMenu.popup(sortButton)

                background: Rectangle {
                    radius: Theme.radiusSmall
                    color: sortButton.down ? Theme.pressed
                                           : sortButton.hovered ? Theme.hover : "transparent"
                    border.width: 1
                    border.color: Theme.border
                }

                contentItem: RowLayout {
                    id: sortRow
                    anchors.centerIn: parent
                    spacing: 5
                    layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                    AppIcon {
                        name: "list"
                        size: 13
                        color: Theme.textMuted
                    }

                    Text {
                        text: sortButton.text
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textMuted
                    }

                    AppIcon {
                        name: "chevron-down"
                        size: 11
                        color: Theme.textFaint
                    }
                }
            }

            Item { Layout.fillWidth: true }

            IconButton {
                iconName: "grid"
                text: qsTrId("Card view")
                buttonSize: 28
                iconSize: 15
                checked: settings.listViewMode === 0
                onClicked: settings.listViewMode = 0
            }

            IconButton {
                iconName: "list"
                text: qsTrId("Compact view")
                buttonSize: 28
                iconSize: 15
                checked: settings.listViewMode === 1
                onClicked: settings.listViewMode = 1
            }

            IconButton {
                iconName: "import"
                text: qsTrId("Import TXT or Markdown")
                buttonSize: 28
                iconSize: 15
                onClicked: root.importRequested()
            }
        }

        // Notes ----------------------------------------------------------
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: noteList
                anchors.fill: parent
                clip: true
                spacing: settings.listViewMode === 1 ? 5 : 8
                topMargin: 2
                bottomMargin: 16
                model: app.notes
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                add: Transition {
                    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationBase }
                }

                delegate: NoteCard {
                    compact: settings.listViewMode === 1

                    onExportRequested: function(noteId, format) {
                        root.exportRequested(noteId, format);
                    }
                    onMoveRequested: function(noteId) {
                        root.moveRequested(noteId);
                    }
                    onDeleteForeverRequested: function(noteId, title) {
                        root.deleteForeverRequested(noteId, title);
                    }
                    onEmptyTrashRequested: root.emptyTrashRequested()
                }
            }

            EmptyState {
                anchors.fill: parent
                visible: app.notes.count === 0
                iconName: app.searchText.length > 0 ? "search"
                                                    : app.currentFilter === "trash" ? "trash"
                                                                                    : app.currentFilter === "archived" ? "archive"
                                                                                                                                          : "note"
                title: app.searchText.length > 0 ? qsTrId("No results found")
                                                 : app.currentFilter === "trash" ? qsTrId("Trash is empty")
                                                                                 : app.currentFilter === "archived" ? qsTrId("Archive is empty")
                                                                                                                     : app.currentFilter === "favorites" ? qsTrId("No favorite notes")
                                                                                                                                                          : qsTrId("No notes yet")
                description: app.searchText.length > 0
                             ? qsTrId("Try another phrase or clear the search.")
                             : app.currentFilter === "trash"
                               ? qsTrId("Deleted notes stay here until you empty the trash.")
                               : qsTrId("Start with a new note; everything is saved automatically.")
                actionText: app.searchText.length > 0 ? qsTrId("Clear search")
                                                       : (app.currentFilter === "trash" ? "" : qsTrId("New note"))
                actionIcon: app.searchText.length > 0 ? "close" : "plus"
                onActionClicked: {
                    if (app.searchText.length > 0)
                        app.setSearch("");
                    else
                        root.newNoteRequested();
                }
            }
        }
    }

    ThemedMenu {
        id: sortMenu

        StyledMenuItem {
            text: qsTrId("Last edited")
            iconName: "clock"
            accentText: app.sortKey === 0
            onTriggered: app.sortKey = 0
        }
        StyledMenuItem {
            text: qsTrId("Oldest edited")
            iconName: "clock"
            accentText: app.sortKey === 1
            onTriggered: app.sortKey = 1
        }
        StyledMenuItem {
            text: qsTrId("Newest created")
            iconName: "plus"
            accentText: app.sortKey === 2
            onTriggered: app.sortKey = 2
        }
        StyledMenuItem {
            text: qsTrId("Oldest created")
            iconName: "plus"
            accentText: app.sortKey === 3
            onTriggered: app.sortKey = 3
        }
        StyledMenuItem {
            text: qsTrId("Title (A–Z)")
            iconName: "text"
            accentText: app.sortKey === 4
            onTriggered: app.sortKey = 4
        }
    }
}
