import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool mobile: false

    signal backRequested()
    signal exportRequested(int noteId, string format)
    signal moveRequested(int noteId)
    signal deleteForeverRequested(int noteId, string title)

    color: Theme.background

    readonly property color statusColor: app.editor.saveStatus === "error" ? Theme.destructive
                                        : app.editor.saveStatus === "dirty" ? Theme.warning
                                                                            : app.editor.saveStatus === "saving" ? Theme.accent
                                                                                                                 : Theme.success

    property var textColors: ["transparent", "#ffa430", "#f14d4c", "#2acc8a",
                              "#4f8cff", "#9a6bff", "#e05fb0", "#89898b"]
    property var highlightColors: ["transparent", "#33ffa430", "#33f14d4c",
                                   "#332acc8a", "#334f8cff", "#339a6bff"]

    property int storedSelectionStart: 0
    property int storedSelectionEnd: 0
    property int storedCursorPosition: 0

    // ------------------------------------------------------------------
    // Formatting helpers
    // ------------------------------------------------------------------
    function applyFormat(command, value) {
        if (!app.editor.hasNote || app.editor.readOnly)
            return;
        var start = body.selectionStart;
        var end = body.selectionEnd;
        var cursor = body.cursorPosition;
        app.editor.applyCommand(command, start, end, cursor, value);
        body.forceActiveFocus();
    }

    function applyShortcut(command) {
        applyFormat(command, undefined);
    }

    function toggleHeading(level) {
        var target = (level > 0 && app.editor.headingLevel === level) ? 0 : level;
        applyFormat("heading", target);
    }

    function toggleList(type) {
        applyFormat("list", type);
    }

    function toggleAlignment(alignment) {
        applyFormat("align", alignment);
    }

    function openColorPopup(popup, button) {
        storedSelectionStart = body.selectionStart;
        storedSelectionEnd = body.selectionEnd;
        storedCursorPosition = body.cursorPosition;
        popup.popup(button);
    }

    function applyStoredColor(command, color) {
        app.editor.applyCommand(command, storedSelectionStart, storedSelectionEnd,
                                storedCursorPosition, color);
        body.forceActiveFocus();
    }

    function undoEdit() {
        app.editor.undo();
        body.forceActiveFocus();
    }

    function redoEdit() {
        app.editor.redo();
        body.forceActiveFocus();
    }

    // ------------------------------------------------------------------
    // No note selected
    // ------------------------------------------------------------------
    EmptyState {
        anchors.fill: parent
        visible: !app.editor.hasNote
        iconName: "note"
        title: qsTrId("No note open")
        description: qsTrId("Select a note from the list or create a new one.")
        actionText: qsTrId("New note")
        actionIcon: "plus"
        onActionClicked: app.createNote()
    }

    // ------------------------------------------------------------------
    // Editor
    // ------------------------------------------------------------------
    ColumnLayout {
        visible: app.editor.hasNote
        anchors.centerIn: parent
        width: Math.max(220, Math.min(parent.width - (root.mobile ? 24 : 56), Theme.editorMaxWidth))
        height: Math.max(120, parent.height - (root.mobile ? 16 : 32))
        spacing: 0

        // Header ---------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: 5
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            IconButton {
                visible: root.mobile
                iconName: "chevron-right"
                text: qsTrId("Back to list")
                buttonSize: 32
                onClicked: root.backRequested()
            }

            Rectangle {
                visible: app.editor.folderName.length > 0
                implicitWidth: folderHeaderLabel.implicitWidth + 20
                implicitHeight: 24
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
                        color: app.editor.folderColor
                    }

                    Text {
                        id: folderHeaderLabel
                        text: app.editor.folderName
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontCaption
                        color: Theme.textMuted
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 6
                height: 6
                radius: 3
                color: root.statusColor
                Layout.alignment: Qt.AlignVCenter
            }

            Text {
                text: app.editor.saveStatusLabel
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                color: app.editor.saveStatus === "error" ? Theme.destructive : Theme.textMuted
                Layout.alignment: Qt.AlignVCenter
            }

            IconButton {
                iconName: "star"
                filled: app.editor.favorite
                idleColor: app.editor.favorite ? Theme.accent : Theme.textSecondary
                text: app.editor.favorite ? qsTrId("Remove from favorites") : qsTrId("Add to favorites")
                buttonSize: 30
                iconSize: 16
                onClicked: app.toggleFavorite(app.editor.noteId)
            }

            IconButton {
                iconName: "check"
                text: qsTrId("Save (Ctrl+S)")
                buttonSize: 30
                iconSize: 16
                onClicked: app.saveCurrentNote()
            }

            IconButton {
                id: moreButton
                iconName: "more"
                text: qsTrId("More options")
                buttonSize: 30
                iconSize: 16
                onClicked: editorMenu.popup(moreButton)
            }
        }

        // Title ----------------------------------------------------------
        TextField {
            id: titleField
            Layout.fillWidth: true
            Layout.topMargin: 12
            text: app.editor.title
            placeholderText: qsTrId("Note title")
            readOnly: app.editor.readOnly
            selectByMouse: true
            color: Theme.text
            placeholderTextColor: Theme.textFaint
            selectionColor: Theme.selection
            selectedTextColor: Theme.selectionText
            font.family: Theme.fontFamily
            font.pixelSize: root.mobile ? 23 : 28
            font.weight: Theme.weightSemiBold
            horizontalAlignment: localization.rtl ? TextInput.AlignRight : TextInput.AlignLeft
            background: null
            leftPadding: 0
            rightPadding: 0
            topPadding: 2
            bottomPadding: 2
            onTextEdited: app.editor.setTitle(text)
        }

        // Metadata -------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 2
            spacing: 10
            layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

            Text {
                text: app.editor.modifiedLabel
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                color: Theme.textFaint
                elide: Text.ElideRight
            }

            Item { Layout.fillWidth: true }

            Text {
                text: localization.integer(app.editor.wordCount) + " " + qsTrId("words")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                color: Theme.textFaint
            }

            Text {
                text: localization.integer(app.editor.characterCount) + " " + qsTrId("characters")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontCaption
                color: Theme.textFaint
            }
        }

        // Trash notice ---------------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 10
            visible: app.editor.trashed
            implicitHeight: 40
            radius: Theme.radiusSmall
            color: Theme.destructiveSoft
            border.width: 1
            border.color: Theme.alpha(Theme.destructive, 0.35)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 12
                spacing: 8
                layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

                AppIcon {
                    name: "trash"
                    size: 16
                    color: Theme.destructive
                }

                Text {
                    Layout.fillWidth: true
                    text: qsTrId("This note is in the trash and is read-only.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSmall
                    color: Theme.text
                    elide: Text.ElideRight
                }

                ActionButton {
                    text: qsTrId("Restore")
                    iconName: "restore"
                    compact: true
                    onClicked: app.restoreNote(app.editor.noteId)
                }
            }
        }

        // Formatting toolbar --------------------------------------------
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 10
            implicitHeight: toolbarFlow.implicitHeight + 12
            radius: Theme.radiusMedium
            color: Theme.raised
            border.width: 1
            border.color: Theme.border
            opacity: app.editor.readOnly ? 0.55 : 1.0

            Flow {
                id: toolbarFlow
                x: 6
                y: 6
                width: parent.width - 12
                spacing: 3

                FormatButton {
                    iconName: "undo"
                    tooltip: qsTrId("Undo (Ctrl+Z)")
                    enabled: app.editor.canUndo && !app.editor.readOnly
                    onClicked: root.undoEdit()
                }

                FormatButton {
                    iconName: "redo"
                    tooltip: qsTrId("Redo (Ctrl+Shift+Z)")
                    enabled: app.editor.canRedo && !app.editor.readOnly
                    onClicked: root.redoEdit()
                }

                Item { width: 5; height: 20 }

                FormatButton {
                    label: "B"
                    tooltip: qsTrId("Bold (Ctrl+B)")
                    fontBold: true
                    checked: app.editor.bold
                    enabled: !app.editor.readOnly
                    onClicked: root.applyShortcut("bold")
                }

                FormatButton {
                    label: "I"
                    tooltip: qsTrId("Italic (Ctrl+I)")
                    fontItalic: true
                    checked: app.editor.italic
                    enabled: !app.editor.readOnly
                    onClicked: root.applyShortcut("italic")
                }

                FormatButton {
                    label: "U"
                    tooltip: qsTrId("Underline (Ctrl+U)")
                    fontUnderline: true
                    checked: app.editor.underline
                    enabled: !app.editor.readOnly
                    onClicked: root.applyShortcut("underline")
                }

                FormatButton {
                    label: "S"
                    tooltip: qsTrId("Strikethrough")
                    fontStrikeout: true
                    checked: app.editor.strikeOut
                    enabled: !app.editor.readOnly
                    onClicked: root.applyShortcut("strike")
                }

                Item { width: 5; height: 20 }

                FormatButton {
                    label: qsTrId("Text")
                    tooltip: qsTrId("Normal text")
                    checked: app.editor.headingLevel === 0
                    enabled: !app.editor.readOnly
                    onClicked: root.applyFormat("heading", 0)
                }

                FormatButton {
                    label: qsTrId("H1")
                    tooltip: qsTrId("Heading 1")
                    fontBold: true
                    checked: app.editor.headingLevel === 1
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleHeading(1)
                }

                FormatButton {
                    label: qsTrId("H2")
                    tooltip: qsTrId("Heading 2")
                    fontBold: true
                    checked: app.editor.headingLevel === 2
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleHeading(2)
                }

                FormatButton {
                    label: qsTrId("H3")
                    tooltip: qsTrId("Heading 3")
                    fontBold: true
                    checked: app.editor.headingLevel === 3
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleHeading(3)
                }

                Item { width: 5; height: 20 }

                FormatButton {
                    label: "•"
                    tooltip: qsTrId("Bullet list")
                    checked: app.editor.listType === 1
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleList(1)
                }

                FormatButton {
                    label: qsTrId("1.")
                    tooltip: qsTrId("Numbered list")
                    checked: app.editor.listType === 2
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleList(2)
                }

                Item { width: 5; height: 20 }

                FormatButton {
                    iconName: "align-right"
                    tooltip: qsTrId("Align right")
                    checked: app.editor.alignment === 0
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleAlignment(0)
                }

                FormatButton {
                    iconName: "align-center"
                    tooltip: qsTrId("Align center")
                    checked: app.editor.alignment === 1
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleAlignment(1)
                }

                FormatButton {
                    iconName: "align-left"
                    tooltip: qsTrId("Align left")
                    checked: app.editor.alignment === 2
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleAlignment(2)
                }

                FormatButton {
                    iconName: "align-justify"
                    tooltip: qsTrId("Justify")
                    checked: app.editor.alignment === 3
                    enabled: !app.editor.readOnly
                    onClicked: root.toggleAlignment(3)
                }

                Item { width: 5; height: 20 }

                FormatButton {
                    id: textColorButton
                    iconName: "text"
                    tooltip: qsTrId("Text color")
                    enabled: !app.editor.readOnly
                    onClicked: root.openColorPopup(textColorPopup, textColorButton)
                }

                FormatButton {
                    id: highlightButton
                    iconName: "highlight"
                    tooltip: qsTrId("Highlight")
                    enabled: !app.editor.readOnly
                    onClicked: root.openColorPopup(highlightPopup, highlightButton)
                }

                FormatButton {
                    iconName: "close"
                    tooltip: qsTrId("Clear formatting")
                    enabled: !app.editor.readOnly
                    onClicked: root.applyFormat("clearFormat", undefined)
                }
            }
        }

        // Body -----------------------------------------------------------
        ScrollView {
            id: bodyScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
            TextArea {
                id: body
                width: bodyScroll.availableWidth
                readOnly: app.editor.readOnly
                enabled: app.editor.hasNote
                textFormat: TextEdit.RichText
                wrapMode: TextEdit.Wrap
                selectByMouse: true
                persistentSelection: true
                mouseSelectionMode: TextEdit.SelectCharacters
                color: Theme.text
                placeholderText: qsTrId("Start writing…")
                placeholderTextColor: Theme.textFaint
                selectionColor: Theme.selection
                selectedTextColor: Theme.selectionText
                font.family: Theme.fontFamily
                font.pixelSize: 15
                leftPadding: 2
                rightPadding: 2
                topPadding: 0
                bottomPadding: 24
                background: null

                onCursorPositionChanged: app.editor.updateFormatState(selectionStart, selectionEnd, cursorPosition)
                onSelectionStartChanged: app.editor.updateFormatState(selectionStart, selectionEnd, cursorPosition)
                onSelectionEndChanged: app.editor.updateFormatState(selectionStart, selectionEnd, cursorPosition)
            }
        }
    }

    // Popups -------------------------------------------------------------
    ColorGridPopup {
        id: textColorPopup
        titleText: qsTrId("Text color")
        colors: root.textColors
        onColorChosen: function(color, reset) {
            root.applyStoredColor("textColor", reset ? "transparent" : color);
        }
    }

    ColorGridPopup {
        id: highlightPopup
        titleText: qsTrId("Highlight color")
        colors: root.highlightColors
        onColorChosen: function(color, reset) {
            root.applyStoredColor("highlight", reset ? "transparent" : color);
        }
    }

    ThemedMenu {
        id: editorMenu

        StyledMenuItem {
            text: qsTrId("Save")
            iconName: "check"
            shortcutText: "Ctrl+S"
            onTriggered: app.saveCurrentNote()
        }

        StyledMenuItem {
            text: app.editor.favorite ? qsTrId("Remove from favorites") : qsTrId("Add to favorites")
            iconName: "star"
            onTriggered: app.toggleFavorite(app.editor.noteId)
        }

        StyledMenuItem {
            text: app.editor.archived ? qsTrId("Unarchive") : qsTrId("Archive")
            iconName: "archive"
            onTriggered: app.toggleArchive(app.editor.noteId)
        }

        StyledMenuItem {
            text: qsTrId("Move to folder…")
            iconName: "folder"
            onTriggered: root.moveRequested(app.editor.noteId)
        }

        ThemedMenu {
            title: qsTrId("Export")

            StyledMenuItem {
                text: qsTrId("Plain text (TXT)")
                iconName: "text"
                onTriggered: root.exportRequested(app.editor.noteId, "txt")
            }
            StyledMenuItem {
                text: qsTrId("Markdown")
                iconName: "text"
                onTriggered: root.exportRequested(app.editor.noteId, "md")
            }
            StyledMenuItem {
                text: "PDF"
                iconName: "text"
                onTriggered: root.exportRequested(app.editor.noteId, "pdf")
            }
        }

        StyledMenuItem {
            text: app.editor.trashed ? qsTrId("Restore from trash") : qsTrId("Move to trash")
            iconName: app.editor.trashed ? "restore" : "trash"
            destructive: !app.editor.trashed
            onTriggered: {
                if (app.editor.trashed)
                    app.restoreNote(app.editor.noteId);
                else
                    app.trashNote(app.editor.noteId);
            }
        }

        StyledMenuItem {
            visible: app.editor.trashed
            text: qsTrId("Delete forever")
            iconName: "trash"
            destructive: true
            onTriggered: root.deleteForeverRequested(app.editor.noteId,
                                                     app.editor.title.length > 0 ? app.editor.title : qsTrId("Untitled"))
        }
    }

    Connections {
        target: app

        function onTitleFocusRequested() {
            Qt.callLater(function() {
                titleField.forceActiveFocus();
                titleField.selectAll();
            });
        }
    }

    Component.onCompleted: app.editor.attachDocument(body.textDocument)
}
