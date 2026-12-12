#pragma once

#include <QObject>
#include <QVariantMap>
#include <QUrl>

#include "database/NoteRepository.h"
#include "controllers/NoteEditorController.h"
#include "models/FolderListModel.h"
#include "models/NoteListModel.h"

class DatabaseManager;
class FolderRepository;
class LocalizationManager;
class SettingsService;

/**
 * Application facade exposed to QML. It coordinates repositories, models and
 * the editor, but contains no SQL and no visual code.
 */
class ApplicationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(NoteListModel *notes READ notes CONSTANT)
    Q_PROPERTY(FolderListModel *folders READ folders CONSTANT)
    Q_PROPERTY(NoteEditorController *editor READ editor CONSTANT)

    Q_PROPERTY(int allCount READ allCount NOTIFY countsChanged)
    Q_PROPERTY(int favoritesCount READ favoritesCount NOTIFY countsChanged)
    Q_PROPERTY(int recentCount READ recentCount NOTIFY countsChanged)
    Q_PROPERTY(int archivedCount READ archivedCount NOTIFY countsChanged)
    Q_PROPERTY(int trashCount READ trashCount NOTIFY countsChanged)

    Q_PROPERTY(QString currentFilter READ currentFilter NOTIFY filterChanged)
    Q_PROPERTY(int currentFolderId READ currentFolderId NOTIFY filterChanged)
    Q_PROPERTY(QString currentFolderName READ currentFolderName NOTIFY filterChanged)
    Q_PROPERTY(QString filterTitle READ filterTitle NOTIFY filterChanged)
    Q_PROPERTY(QString searchText READ searchText NOTIFY searchChanged)
    Q_PROPERTY(int sortKey READ sortKey WRITE setSortKey NOTIFY sortChanged)

    Q_PROPERTY(QString databasePath READ databasePath NOTIFY databaseInfoChanged)
    Q_PROPERTY(QString databaseSizeLabel READ databaseSizeLabel NOTIFY databaseInfoChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)

public:
    ApplicationController(DatabaseManager *database,
                          NoteRepository *noteRepository,
                          FolderRepository *folderRepository,
                          SettingsService *settings,
                          LocalizationManager *localization = nullptr,
                          QObject *parent = nullptr);

    NoteListModel *notes() const;
    FolderListModel *folders() const;
    NoteEditorController *editor() const;

    int allCount() const;
    int favoritesCount() const;
    int recentCount() const;
    int archivedCount() const;
    int trashCount() const;

    QString currentFilter() const;
    int currentFolderId() const;
    QString currentFolderName() const;
    QString filterTitle() const;
    QString searchText() const;
    int sortKey() const;
    void setSortKey(int key);

    QString databasePath() const;
    QString databaseSizeLabel() const;
    QString appVersion() const;

    Q_INVOKABLE void setFilter(const QString &filter, int folderId = -1);
    Q_INVOKABLE void setSearch(const QString &text);

    Q_INVOKABLE int createNote();
    Q_INVOKABLE void openNote(int noteId);
    Q_INVOKABLE bool saveCurrentNote();

    Q_INVOKABLE void toggleFavorite(int noteId);
    Q_INVOKABLE void toggleArchive(int noteId);
    Q_INVOKABLE void trashNote(int noteId);
    Q_INVOKABLE void restoreNote(int noteId);
    Q_INVOKABLE void deleteForever(int noteId);
    Q_INVOKABLE int emptyTrash();
    Q_INVOKABLE void moveNoteToFolder(int noteId, int folderId);

    Q_INVOKABLE int createFolder(const QString &name, const QString &color);
    Q_INVOKABLE bool renameFolder(int folderId, const QString &name);
    Q_INVOKABLE bool updateFolder(int folderId, const QString &name, const QString &color);
    Q_INVOKABLE bool deleteFolder(int folderId);

    Q_INVOKABLE QString suggestedExportName(int noteId, const QString &format);
    Q_INVOKABLE int noteFolderId(int noteId);
    Q_INVOKABLE bool exportNote(int noteId, const QUrl &fileUrl, const QString &format);
    Q_INVOKABLE QVariantMap importFiles(const QVariantList &urls, int folderId = -1);

    Q_INVOKABLE bool backupDatabase(const QUrl &fileUrl);
    Q_INVOKABLE bool restoreDatabase(const QUrl &fileUrl);

    Q_INVOKABLE void refresh();

signals:
    void countsChanged();
    void filterChanged();
    void searchChanged();
    void sortChanged();
    void databaseInfoChanged();
    void titleFocusRequested();
    void toastRequested(const QString &kind, const QString &message);

private:
    void refreshAll();
    void refreshCounts();
    void updateDatabaseInfo();
    void showToast(const QString &kind, const QString &message);
    bool ensureSaved();
    void ensureCurrentNoteVisible();
    bool noteMatchesCurrentFilter(const Note &note);
    void updateEditorMetadata(int noteId);
    QString folderNameFor(int folderId);
    static QString filterKey(NoteQuery::Filter filter);

    DatabaseManager *m_database = nullptr;
    NoteRepository *m_repository = nullptr;
    FolderRepository *m_folderRepository = nullptr;
    SettingsService *m_settings = nullptr;
    LocalizationManager *m_localization = nullptr;
    NoteListModel *m_notes = nullptr;
    FolderListModel *m_folders = nullptr;
    NoteEditorController *m_editor = nullptr;

    NoteQuery m_query;
    NoteCounts m_counts;
    QString m_search;
    QString m_folderName;
    QString m_databaseSizeLabel;
};
