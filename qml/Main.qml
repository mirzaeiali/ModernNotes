import ModernNotes 1.0
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore
import "components"

ApplicationWindow {
    id: window

    width: 1140
    height: 600
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: "ModernNotes"
    color: Theme.background
    LayoutMirroring.enabled: localization.rtl
    LayoutMirroring.childrenInherit: true

    property bool compactSidebar: settings.sidebarCollapsed || width < 1120
    property bool mobile: width < 780
    property bool mobileEditor: false

    property int pendingDeleteNoteId: -1
    property string pendingDeleteTitle: ""
    property int pendingDeleteFolderId: -1
    property string pendingDeleteFolderName: ""
    property int pendingMoveNoteId: -1
    property int exportNoteId: -1
    property string exportFormat: "txt"
    property url pendingRestoreUrl: ""

    Binding {
        target: Theme
        property: "dark"
        value: settings.darkTheme
    }

    function documentsPath() {
        var path = StandardPaths.writableLocation(StandardPaths.DocumentsLocation);
        if (!path)
            path = StandardPaths.writableLocation(StandardPaths.HomeLocation);
        return path;
    }

    function requestNewNote() {
        var noteId = app.createNote();
        if (noteId >= 0 && window.mobile)
            window.mobileEditor = true;
    }

    function openExport(noteId, format) {
        window.exportNoteId = noteId;
        window.exportFormat = format;

        var suffix = format === "pdf" ? "pdf" : format === "md" ? "md" : "txt";
        var name = app.suggestedExportName(noteId, format);
        var directory = documentsPath();

        exportDialog.defaultSuffix = suffix;
        exportDialog.nameFilters = format === "pdf" ? [qsTrId("PDF (*.pdf)")]
                                : format === "md" ? [qsTrId("Markdown (*.md *.markdown)")]
                                                  : [qsTrId("Plain text (*.txt)")];        exportDialog.currentFolder = Format.fileUrl(directory);
        exportDialog.currentFile = Format.fileUrl(directory + "/" + name);
        exportDialog.open();
    }

    function openMove(noteId) {
        window.pendingMoveNoteId = noteId;
        moveDialog.openFor(noteId, app.noteFolderId(noteId));
    }

    function openBackup() {
        var directory = documentsPath();
        backupDialog.currentFolder = Format.fileUrl(directory);
        backupDialog.currentFile = Format.fileUrl(directory + "/modernnotes-backup-" + Format.todayStamp() + ".db");
        backupDialog.open();
    }

    function handleNewFolder() {
        folderDialog.editFolderId = -1;
        folderDialog.openWith("", "#ffa430");
    }

    function handleEditFolder(folderId, name, color) {
        folderDialog.editFolderId = folderId;
        folderDialog.openWith(name, color);
    }

    function handleDeleteFolder(folderId, name) {
        window.pendingDeleteFolderId = folderId;
        window.pendingDeleteFolderName = name;
        deleteFolderDialog.open();
    }

    function handleDeleteNote(noteId, title) {
        window.pendingDeleteNoteId = noteId;
        window.pendingDeleteTitle = title;
        deleteNoteDialog.open();
    }

    // ------------------------------------------------------------------
    // Workspace
    // ------------------------------------------------------------------
    RowLayout {
        anchors.fill: parent
        spacing: 0
        layoutDirection: localization.rtl ? Qt.RightToLeft : Qt.LeftToRight

        Sidebar {
            id: sidebar
            visible: !window.mobile
            compact: window.compactSidebar
            Layout.fillHeight: true
            Layout.preferredWidth: window.compactSidebar ? Theme.sidebarRailWidth : Theme.sidebarWidth

            onNewNoteRequested: window.requestNewNote()
            onSettingsRequested: settingsPanel.open()
            onShortcutsRequested: shortcutsDialog.open()
            onToggleCompactRequested: settings.sidebarCollapsed = !settings.sidebarCollapsed
            onNewFolderRequested: window.handleNewFolder()
            onEditFolderRequested: function(folderId, name, color) {
                window.handleEditFolder(folderId, name, color);
            }
            onDeleteFolderRequested: function(folderId, name) {
                window.handleDeleteFolder(folderId, name);
            }
        }

        Rectangle {
            visible: !window.mobile
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Theme.divider
        }

        NotesPanel {
            id: notesPanel
            visible: !window.mobile || !window.mobileEditor
            mobile: window.mobile
            Layout.fillHeight: true
            Layout.fillWidth: window.mobile
            Layout.preferredWidth: window.mobile ? 0 : Theme.listWidth
            Layout.minimumWidth: window.mobile ? 0 : 280

            onNewNoteRequested: window.requestNewNote()
            onExportRequested: function(noteId, format) { window.openExport(noteId, format); }
            onMoveRequested: function(noteId) { window.openMove(noteId); }
            onDeleteForeverRequested: function(noteId, title) { window.handleDeleteNote(noteId, title); }
            onEmptyTrashRequested: emptyTrashDialog.open()
            onOpenDrawerRequested: sidebarDrawer.open()
            onImportRequested: importDialog.open()
        }

        Rectangle {
            visible: !window.mobile || !window.mobileEditor
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Theme.divider
        }

        EditorPane {
            id: editorPane
            visible: !window.mobile || window.mobileEditor
            mobile: window.mobile
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: window.mobile ? 0 : 320

            onBackRequested: window.mobileEditor = false
            onExportRequested: function(noteId, format) { window.openExport(noteId, format); }
            onMoveRequested: function(noteId) { window.openMove(noteId); }
            onDeleteForeverRequested: function(noteId, title) { window.handleDeleteNote(noteId, title); }
        }
    }

    // Mobile navigation drawer ------------------------------------------
    Drawer {
        id: sidebarDrawer
        width: Math.min(304, window.width * 0.86)
        height: window.height
        edge: localization.rtl ? Qt.LeftEdge : Qt.RightEdge
        modal: true

        background: Rectangle { color: Theme.sidebar }

        Sidebar {
            width: sidebarDrawer.width
            height: sidebarDrawer.height
            compact: false

            onNewNoteRequested: {
                sidebarDrawer.close();
                window.requestNewNote();
            }
            onSettingsRequested: {
                sidebarDrawer.close();
                settingsPanel.open();
            }
            onShortcutsRequested: {
                sidebarDrawer.close();
                shortcutsDialog.open();
            }
            onNewFolderRequested: {
                sidebarDrawer.close();
                window.handleNewFolder();
            }
            onEditFolderRequested: function(folderId, name, color) {
                sidebarDrawer.close();
                window.handleEditFolder(folderId, name, color);
            }
            onDeleteFolderRequested: function(folderId, name) {
                sidebarDrawer.close();
                window.handleDeleteFolder(folderId, name);
            }
            onNavigated: sidebarDrawer.close()
        }
    }

    // Toasts -------------------------------------------------------------
    Toast {
        id: toast
        width: Math.min(window.width - 32, 640)
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24
        anchors.horizontalCenter: parent.horizontalCenter
    }

    Connections {
        target: app
        function onToastRequested(kind, message) {
            toast.show(kind, message);
        }
    }

    Connections {
        target: app.editor
        function onNoteChanged() {
            if (app.editor.hasNote) {
                if (window.mobile)
                    window.mobileEditor = true;
            } else if (window.mobile) {
                window.mobileEditor = false;
            }
        }
    }

    // Keyboard shortcuts -------------------------------------------------
    Shortcut {
        sequence: "Ctrl+N"
        onActivated: window.requestNewNote()
    }

    Shortcut {
        sequence: "Ctrl+S"
        onActivated: app.saveCurrentNote()
    }

    Shortcut {
        sequence: "Ctrl+F"
        onActivated: {
            if (window.mobile)
                window.mobileEditor = false;
            Qt.callLater(function() { notesPanel.focusSearch(); });
        }
    }

    Shortcut {
        sequence: "Ctrl+Z"
        onActivated: if (app.editor.hasNote) editorPane.undoEdit()
    }

    Shortcut {
        sequence: "Ctrl+Shift+Z"
        onActivated: if (app.editor.hasNote) editorPane.redoEdit()
    }

    Shortcut {
        sequence: "Ctrl+Y"
        onActivated: if (app.editor.hasNote) editorPane.redoEdit()
    }

    Shortcut {
        sequence: "Ctrl+B"
        onActivated: if (app.editor.hasNote) editorPane.applyShortcut("bold")
    }

    Shortcut {
        sequence: "Ctrl+I"
        onActivated: if (app.editor.hasNote) editorPane.applyShortcut("italic")
    }

    Shortcut {
        sequence: "Ctrl+U"
        onActivated: if (app.editor.hasNote) editorPane.applyShortcut("underline")
    }

    Shortcut {
        sequence: "Esc"
        onActivated: if (window.mobile && window.mobileEditor) window.mobileEditor = false
    }

    // Dialogs ------------------------------------------------------------
    ConfirmDialog {
        id: deleteNoteDialog
        titleText: qsTrId("Delete note forever")
        message: qsTrId("The note “%1” will be deleted forever. This cannot be undone.").arg(window.pendingDeleteTitle)
        confirmText: qsTrId("Delete forever")
        destructive: true
        onAccepted: app.deleteForever(window.pendingDeleteNoteId)
    }

    ConfirmDialog {
        id: emptyTrashDialog
        titleText: qsTrId("Empty trash")
        message: qsTrId("All %1 notes in the trash will be deleted forever. This cannot be undone.").arg(localization.integer(app.trashCount))
        confirmText: qsTrId("Empty")
        destructive: true
        onAccepted: app.emptyTrash()
    }

    ConfirmDialog {
        id: deleteFolderDialog
        titleText: qsTrId("Delete folder")
        message: qsTrId("The folder “%1” will be deleted. Its notes are kept and moved to “No folder”.").arg(window.pendingDeleteFolderName)
        confirmText: qsTrId("Delete folder")
        destructive: true
        onAccepted: app.deleteFolder(window.pendingDeleteFolderId)
    }

    ConfirmDialog {
        id: restoreConfirmDialog
        titleText: qsTrId("Restore backup")
        message: qsTrId("The current database will be replaced with the selected file. A safety copy is kept automatically before the replacement.")
        confirmText: qsTrId("Restore")
        onAccepted: {
            if (window.pendingRestoreUrl.toString().length > 0)
                app.restoreDatabase(window.pendingRestoreUrl);
        }
    }

    FolderDialog {
        id: folderDialog
        property int editFolderId: -1
        titleText: editFolderId >= 0 ? qsTrId("Edit folder") : qsTrId("New folder")
        confirmText: editFolderId >= 0 ? qsTrId("Save") : qsTrId("Create folder")
        onAccepted: {
            if (editFolderId >= 0)
                app.updateFolder(editFolderId, folderName, selectedColor);
            else
                app.createFolder(folderName, selectedColor);
        }
    }

    MoveDialog {
        id: moveDialog
        onFolderChosen: function(folderId) {
            if (window.pendingMoveNoteId >= 0)
                app.moveNoteToFolder(window.pendingMoveNoteId, folderId);
        }
    }

    SettingsPanel {
        id: settingsPanel
        objectName: "settingsPanel"
        onBackupRequested: window.openBackup()
        onRestoreRequested: restoreDialog.open()
        onShortcutsRequested: shortcutsDialog.open()
    }

    ShortcutsDialog {
        id: shortcutsDialog
    }

    // File dialogs -------------------------------------------------------
    FileDialog {
        id: exportDialog
        title: qsTrId("Export note")
        fileMode: FileDialog.SaveFile
        onAccepted: {
            if (window.exportNoteId >= 0 && exportDialog.selectedFile.toString().length > 0)
                app.exportNote(window.exportNoteId, exportDialog.selectedFile, window.exportFormat);
        }
    }

    FileDialog {
        id: importDialog
        title: qsTrId("Import notes")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTrId("Text files (*.txt *.md *.markdown)"), qsTrId("All files (*)")]
        onAccepted: {
            var files = [];
            for (var i = 0; i < importDialog.selectedFiles.length; ++i)
                files.push(importDialog.selectedFiles[i]);
            if (files.length > 0)
                app.importFiles(files);
        }
    }

    FileDialog {
        id: backupDialog
        title: qsTrId("Save database backup")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "db"
        nameFilters: [qsTrId("Database backup (*.db)"), qsTrId("All files (*)")]
        onAccepted: {
            if (backupDialog.selectedFile.toString().length > 0)
                app.backupDatabase(backupDialog.selectedFile);
        }
    }

    FileDialog {
        id: restoreDialog
        title: qsTrId("Open backup file")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTrId("Database backup (*.db)"), qsTrId("All files (*)")]
        onAccepted: {
            if (restoreDialog.selectedFile.toString().length > 0) {
                window.pendingRestoreUrl = restoreDialog.selectedFile;
                restoreConfirmDialog.open();
            }
        }
    }

    onClosing: function(close) {
        if (!app.editor.saveNow())
            close.accepted = false;
    }
}
