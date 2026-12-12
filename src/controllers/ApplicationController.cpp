#include "controllers/ApplicationController.h"

#include "controllers/NoteEditorController.h"
#include "database/DatabaseManager.h"
#include "database/FolderRepository.h"
#include "localization/LocalizationManager.h"
#include "models/FolderListModel.h"
#include "models/NoteListModel.h"
#include "services/BackupService.h"
#include "services/ExportService.h"
#include "services/ImportService.h"
#include "services/SettingsService.h"
#include "utils/PersianDate.h"

#include <QColor>
#include <QCoreApplication>
#include <QFileInfo>
#include <QUrl>

namespace {

QString trText(const char *id)
{
    return QCoreApplication::translate("", id);
}

} // namespace

ApplicationController::ApplicationController(DatabaseManager *database,
                                             NoteRepository *noteRepository,
                                             FolderRepository *folderRepository,
                                             SettingsService *settings,
                                             LocalizationManager *localization,
                                             QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_repository(noteRepository)
    , m_folderRepository(folderRepository)
    , m_settings(settings)
    , m_localization(localization)
{
    m_notes = new NoteListModel(m_repository, m_localization, this);
    m_folders = new FolderListModel(m_folderRepository, this);
    m_editor = new NoteEditorController(m_repository, m_settings, m_localization, this);

    m_query.filter = NoteQuery::All;
    m_query.sort = static_cast<NoteQuery::Sort>(m_settings ? m_settings->sortKey()
                                                            : static_cast<int>(NoteQuery::ModifiedDesc));

    connect(m_editor, &NoteEditorController::noteSaved, this, [this](int noteId) {
        if (m_notes)
            m_notes->refreshNote(noteId);
        refreshCounts();
        updateDatabaseInfo();
    });
    connect(m_editor, &NoteEditorController::saveFailed, this, [this](const QString &message) {
        showToast(QStringLiteral("error"), message);
    });

    m_databaseSizeLabel = m_localization
        ? m_localization->fileSize(m_database ? m_database->fileSize() : 0)
        : PersianDate::humanFileSize(m_database ? m_database->fileSize() : 0);
    if (m_localization) {
        connect(m_localization, &LocalizationManager::retranslate, this, [this]() {
            updateDatabaseInfo();
            emit filterChanged();
        });
    }
    refreshAll();
}

NoteListModel *ApplicationController::notes() const
{
    return m_notes;
}

FolderListModel *ApplicationController::folders() const
{
    return m_folders;
}

NoteEditorController *ApplicationController::editor() const
{
    return m_editor;
}

int ApplicationController::allCount() const
{
    return m_counts.all;
}

int ApplicationController::favoritesCount() const
{
    return m_counts.favorites;
}

int ApplicationController::recentCount() const
{
    return m_counts.recent;
}

int ApplicationController::archivedCount() const
{
    return m_counts.archived;
}

int ApplicationController::trashCount() const
{
    return m_counts.trash;
}

QString ApplicationController::currentFilter() const
{
    return filterKey(m_query.filter);
}

int ApplicationController::currentFolderId() const
{
    return m_query.filter == NoteQuery::Folder ? m_query.folderId : -1;
}

QString ApplicationController::currentFolderName() const
{
    return m_folderName;
}

QString ApplicationController::filterTitle() const
{
    switch (m_query.filter) {
    case NoteQuery::Favorites:
        return trText("Favorites");
    case NoteQuery::Recent:
        return trText("Recent");
    case NoteQuery::Archived:
        return trText("Archived");
    case NoteQuery::Trash:
        return trText("Trash");
    case NoteQuery::Folder:
        return m_folderName.isEmpty() ? trText("Folder") : m_folderName;
    case NoteQuery::All:
    default:
        return trText("All notes");
    }
}

QString ApplicationController::searchText() const
{
    return m_search;
}

int ApplicationController::sortKey() const
{
    return static_cast<int>(m_query.sort);
}

void ApplicationController::setSortKey(int key)
{
    const int bounded = qBound(0, key, 4);
    if (static_cast<int>(m_query.sort) == bounded)
        return;
    m_query.sort = static_cast<NoteQuery::Sort>(bounded);
    if (m_settings)
        m_settings->setSortKey(bounded);
    refreshAll();
    emit sortChanged();
}

QString ApplicationController::databasePath() const
{
    return m_database ? m_database->databasePath() : QString();
}

QString ApplicationController::databaseSizeLabel() const
{
    return m_databaseSizeLabel;
}

QString ApplicationController::appVersion() const
{
    return QCoreApplication::applicationVersion();
}

QString ApplicationController::filterKey(NoteQuery::Filter filter)
{
    switch (filter) {
    case NoteQuery::Favorites:
        return QStringLiteral("favorites");
    case NoteQuery::Recent:
        return QStringLiteral("recent");
    case NoteQuery::Archived:
        return QStringLiteral("archived");
    case NoteQuery::Trash:
        return QStringLiteral("trash");
    case NoteQuery::Folder:
        return QStringLiteral("folder");
    case NoteQuery::All:
    default:
        return QStringLiteral("all");
    }
}

void ApplicationController::setFilter(const QString &filter, int folderId)
{
    const QString key = filter.trimmed().toLower();
    NoteQuery::Filter nextFilter = NoteQuery::All;
    if (key == QStringLiteral("favorites") || key == QStringLiteral("favorite"))
        nextFilter = NoteQuery::Favorites;
    else if (key == QStringLiteral("recent") || key == QStringLiteral("recently"))
        nextFilter = NoteQuery::Recent;
    else if (key == QStringLiteral("archived") || key == QStringLiteral("archive"))
        nextFilter = NoteQuery::Archived;
    else if (key == QStringLiteral("trash"))
        nextFilter = NoteQuery::Trash;
    else if (key == QStringLiteral("folder"))
        nextFilter = NoteQuery::Folder;

    QString folderName;
    int nextFolderId = -1;
    if (nextFilter == NoteQuery::Folder) {
        if (folderId < 0) {
            nextFilter = NoteQuery::All;
        } else {
            Folder folder;
            QString error;
            if (!m_folderRepository->get(folderId, &folder, &error)) {
                showToast(QStringLiteral("error"),
                          error.isEmpty() ? trText("Folder not found.") : error);
                nextFilter = NoteQuery::All;
            } else {
                folderName = folder.name;
                nextFolderId = folder.id;
            }
        }
    }

    if (m_query.filter == nextFilter && m_query.folderId == nextFolderId
        && m_query.search.isEmpty()) {
        return;
    }

    m_query.filter = nextFilter;
    m_query.folderId = nextFolderId;
    m_query.search.clear();
    m_search.clear();
    m_folderName = folderName;

    refreshAll();
    ensureCurrentNoteVisible();

    emit filterChanged();
    emit searchChanged();
}

void ApplicationController::setSearch(const QString &text)
{
    if (m_search == text)
        return;

    m_search = text;
    m_query.search = text;
    if (!m_notes->setQuery(m_query) && !m_notes->lastError().isEmpty())
        showToast(QStringLiteral("error"), m_notes->lastError());
    emit searchChanged();
}

void ApplicationController::refresh()
{
    refreshAll();
    ensureCurrentNoteVisible();
}

void ApplicationController::refreshAll()
{
    m_query.search = m_search;
    if (!m_notes->setQuery(m_query) && !m_notes->lastError().isEmpty())
        showToast(QStringLiteral("error"), m_notes->lastError());
    m_folders->refresh();
    refreshCounts();
    updateDatabaseInfo();
}

void ApplicationController::refreshCounts()
{
    QString error;
    const NoteCounts counts = m_repository->counts(&error);
    if (!error.isEmpty()) {
        showToast(QStringLiteral("error"), error);
        return;
    }
    m_counts = counts;
    emit countsChanged();
}

void ApplicationController::updateDatabaseInfo()
{
    const qint64 size = m_database ? m_database->fileSize() : 0;
    const QString label = m_localization ? m_localization->fileSize(size)
                                         : PersianDate::humanFileSize(size);
    if (label == m_databaseSizeLabel)
        return;
    m_databaseSizeLabel = label;
    emit databaseInfoChanged();
}

void ApplicationController::showToast(const QString &kind, const QString &message)
{
    if (message.trimmed().isEmpty())
        return;
    emit toastRequested(kind, message);
}

bool ApplicationController::ensureSaved()
{
    if (!m_editor->hasNote() || !m_editor->dirty())
        return true;
    return m_editor->saveNow();
}

int ApplicationController::createNote()
{
    if (!ensureSaved())
        return -1;

    bool filterDidChange = false;
    bool searchCleared = false;

    if (!m_search.isEmpty()) {
        m_search.clear();
        m_query.search.clear();
        searchCleared = true;
    }

    if (m_query.filter == NoteQuery::Trash || m_query.filter == NoteQuery::Archived
        || m_query.filter == NoteQuery::Favorites) {
        m_query.filter = NoteQuery::All;
        m_query.folderId = -1;
        m_folderName.clear();
        filterDidChange = true;
    }

    const int folderId = m_query.filter == NoteQuery::Folder ? m_query.folderId : -1;

    QString error;
    const int noteId = m_repository->create(folderId, &error);
    if (noteId < 0) {
        showToast(QStringLiteral("error"), error);
        return -1;
    }

    refreshAll();
    openNote(noteId);
    emit titleFocusRequested();

    if (filterDidChange)
        emit filterChanged();
    if (searchCleared)
        emit searchChanged();

    return noteId;
}

void ApplicationController::openNote(int noteId)
{
    Note note;
    QString error;
    if (!m_repository->get(noteId, &note, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }
    if (!m_editor->openNote(note))
        return;
}

bool ApplicationController::saveCurrentNote()
{
    if (!m_editor->hasNote()) {
        showToast(QStringLiteral("info"), trText("No note is selected to save."));
        return false;
    }

    const bool wasDirty = m_editor->dirty();
    if (!m_editor->saveNow())
        return false;

    updateDatabaseInfo();
    showToast(wasDirty ? QStringLiteral("success") : QStringLiteral("info"),
              wasDirty ? trText("Note saved.")
                       : trText("All changes are already saved."));
    return true;
}

void ApplicationController::toggleFavorite(int noteId)
{
    Note note;
    QString error;
    if (!m_repository->get(noteId, &note, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }
    if (m_editor->noteId() == noteId && !ensureSaved())
        return;

    const bool next = !note.favorite;
    if (!m_repository->setFavorite(noteId, next, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }

    m_notes->refreshNote(noteId);
    refreshCounts();
    updateEditorMetadata(noteId);
    ensureCurrentNoteVisible();
    showToast(QStringLiteral("success"),
              next ? trText("Added to favorites.") : trText("Removed from favorites."));
}

void ApplicationController::toggleArchive(int noteId)
{
    Note note;
    QString error;
    if (!m_repository->get(noteId, &note, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }
    if (m_editor->noteId() == noteId && !ensureSaved())
        return;

    const bool next = !note.archived;
    if (!m_repository->setArchived(noteId, next, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }

    refreshAll();
    ensureCurrentNoteVisible();
    showToast(QStringLiteral("success"),
              next ? trText("Note archived.")
                   : trText("Note unarchived."));
}

void ApplicationController::trashNote(int noteId)
{
    if (m_editor->noteId() == noteId && !ensureSaved())
        return;

    QString error;
    if (!m_repository->setTrashed(noteId, true, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }

    refreshAll();
    ensureCurrentNoteVisible();
    showToast(QStringLiteral("success"), trText("Note moved to trash."));
}

void ApplicationController::restoreNote(int noteId)
{
    QString error;
    if (!m_repository->setTrashed(noteId, false, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }

    refreshAll();
    ensureCurrentNoteVisible();
    showToast(QStringLiteral("success"), trText("Note restored."));
}

void ApplicationController::deleteForever(int noteId)
{
    QString error;
    if (!m_repository->deletePermanently(noteId, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }

    if (m_editor->noteId() == noteId)
        m_editor->closeNote();

    refreshAll();
    ensureCurrentNoteVisible();
    showToast(QStringLiteral("success"), trText("Note deleted forever."));
}

int ApplicationController::emptyTrash()
{
    QString error;
    const int removed = m_repository->emptyTrash(&error);
    if (removed < 0) {
        showToast(QStringLiteral("error"), error);
        return 0;
    }

    if (m_editor->hasNote() && m_editor->trashed())
        m_editor->closeNote();

    refreshAll();
    ensureCurrentNoteVisible();

    if (removed == 0) {
        showToast(QStringLiteral("info"), trText("Trash is already empty."));
    } else {
        showToast(QStringLiteral("success"),
                  trText("%1 notes were deleted forever.")
                      .arg(m_localization ? m_localization->integer(removed)
                                          : PersianDate::toPersianDigits(QString::number(removed))));
    }
    return removed;
}

void ApplicationController::moveNoteToFolder(int noteId, int folderId)
{
    if (m_editor->noteId() == noteId && !ensureSaved())
        return;

    QString error;
    if (!m_repository->moveToFolder(noteId, folderId, &error)) {
        showToast(QStringLiteral("error"), error);
        return;
    }

    m_notes->refreshNote(noteId);
    m_folders->refresh();
    refreshCounts();
    updateEditorMetadata(noteId);
    ensureCurrentNoteVisible();

    if (folderId < 0) {
        showToast(QStringLiteral("success"), trText("Note removed from folder."));
    } else {
        const QString name = folderNameFor(folderId);
        showToast(QStringLiteral("success"),
                  trText("Note moved to folder “%1”.").arg(name));
    }
}

int ApplicationController::createFolder(const QString &name, const QString &color)
{
    QColor folderColor(color);
    if (!folderColor.isValid())
        folderColor = QColor(QStringLiteral("#ffa430"));

    QString error;
    const int id = m_folderRepository->create(name, folderColor, &error);
    if (id < 0) {
        showToast(QStringLiteral("error"),
                  error.isEmpty() ? trText("Could not create the folder.") : error);
        return -1;
    }

    m_folders->refresh();
    showToast(QStringLiteral("success"), trText("Folder “%1” created.").arg(name.trimmed()));
    return id;
}

bool ApplicationController::renameFolder(int folderId, const QString &name)
{
    QString error;
    if (!m_folderRepository->rename(folderId, name, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    if (m_query.filter == NoteQuery::Folder && m_query.folderId == folderId) {
        m_folderName = name.trimmed();
        emit filterChanged();
    }
    m_folders->refresh();
    showToast(QStringLiteral("success"), trText("Folder name changed."));
    return true;
}

bool ApplicationController::updateFolder(int folderId, const QString &name, const QString &color)
{
    Folder folder;
    QString error;
    if (!m_folderRepository->get(folderId, &folder, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    const QString trimmed = name.trimmed();
    if (trimmed != folder.name && !m_folderRepository->rename(folderId, trimmed, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    const QColor targetColor(color);
    if (targetColor.isValid() && targetColor.name(QColor::HexRgb) != folder.color.name(QColor::HexRgb)) {
        if (!m_folderRepository->setColor(folderId, targetColor, &error)) {
            showToast(QStringLiteral("error"), error);
            return false;
        }
    }

    if (m_query.filter == NoteQuery::Folder && m_query.folderId == folderId) {
        m_folderName = trimmed;
        emit filterChanged();
    }
    m_folders->refresh();
    updateEditorMetadata(m_editor->noteId());
    showToast(QStringLiteral("success"), trText("Folder updated."));
    return true;
}

bool ApplicationController::deleteFolder(int folderId)
{
    if (m_query.filter == NoteQuery::Folder && m_query.folderId == folderId) {
        if (!ensureSaved())
            return false;
    }

    QString error;
    if (!m_folderRepository->remove(folderId, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    if (m_query.filter == NoteQuery::Folder && m_query.folderId == folderId) {
        m_query.filter = NoteQuery::All;
        m_query.folderId = -1;
        m_folderName.clear();
        m_search.clear();
        m_query.search.clear();
        emit filterChanged();
        emit searchChanged();
    }

    refreshAll();
    updateEditorMetadata(m_editor->noteId());
    ensureCurrentNoteVisible();
    showToast(QStringLiteral("success"), trText("Folder deleted; its notes were kept."));
    return true;
}

int ApplicationController::noteFolderId(int noteId)
{
    Note note;
    QString error;
    if (m_repository->get(noteId, &note, &error))
        return note.folderId;
    return -1;
}

QString ApplicationController::suggestedExportName(int noteId, const QString &format)
{
    bool formatOk = false;
    const ExportService::Format exportFormat = ExportService::formatFromString(format, &formatOk);
    if (!formatOk)
        return trText("note.txt");

    QString title;
    if (noteId >= 0) {
        Note note;
        QString error;
        if (m_repository->get(noteId, &note, &error))
            title = note.title;
    }
    if (title.trimmed().isEmpty() && m_editor->noteId() == noteId)
        title = m_editor->title();
    return ExportService::suggestedFileName(title, exportFormat);
}

bool ApplicationController::exportNote(int noteId, const QUrl &fileUrl, const QString &format)
{
    if (noteId == m_editor->noteId() && !ensureSaved())
        return false;

    Note note;
    QString error;
    if (!m_repository->get(noteId, &note, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    bool formatOk = false;
    const ExportService::Format exportFormat = ExportService::formatFromString(format, &formatOk);
    if (!formatOk) {
        showToast(QStringLiteral("error"), trText("Unsupported export format."));
        return false;
    }

    QString path = fileUrl.toLocalFile();
    if (path.trimmed().isEmpty()) {
        showToast(QStringLiteral("error"), trText("The export path is not valid."));
        return false;
    }

    QString extension;
    switch (exportFormat) {
    case ExportService::Format::Markdown:
        extension = QStringLiteral("md");
        break;
    case ExportService::Format::Pdf:
        extension = QStringLiteral("pdf");
        break;
    case ExportService::Format::Txt:
    default:
        extension = QStringLiteral("txt");
        break;
    }

    if (QFileInfo(path).suffix().toLower() != extension)
        path += QStringLiteral(".") + extension;

    if (!ExportService::exportNote(note, path, exportFormat, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    QString label = QStringLiteral("TXT");
    if (exportFormat == ExportService::Format::Markdown)
        label = QStringLiteral("Markdown");
    else if (exportFormat == ExportService::Format::Pdf)
        label = QStringLiteral("PDF");

    showToast(QStringLiteral("success"), trText("Note exported as %1.").arg(label));
    return true;
}

QVariantMap ApplicationController::importFiles(const QVariantList &urls, int folderId)
{
    QStringList paths;
    for (const QVariant &value : urls) {
        const QUrl url = value.toUrl();
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
            continue;
        }
        const QString text = value.toString();
        if (!text.isEmpty())
            paths.append(text);
    }

    if (paths.isEmpty()) {
        showToast(QStringLiteral("error"), trText("No file was selected to import."));
        return { { QStringLiteral("imported"), 0 },
                 { QStringLiteral("failed"), 0 },
                 { QStringLiteral("errors"), QString() } };
    }

    int targetFolder = folderId;
    if (targetFolder < 0 && m_query.filter == NoteQuery::Folder)
        targetFolder = m_query.folderId;

    const ImportService::Result result =
        ImportService::importFiles(paths, targetFolder, m_repository);

    if (result.imported > 0) {
        if (m_query.filter == NoteQuery::Trash || m_query.filter == NoteQuery::Archived
            || m_query.filter == NoteQuery::Favorites) {
            m_query.filter = NoteQuery::All;
            m_query.folderId = -1;
            m_folderName.clear();
            emit filterChanged();
        }
        refreshAll();
        if (result.firstNoteId >= 0)
            openNote(result.firstNoteId);
    }

    const int failed = result.errors.size();
    if (result.imported == 0) {
        const QString detail = failed > 0 ? result.errors.first()
                                          : trText("No supported files were found.");
        showToast(QStringLiteral("error"), trText("Import failed: %1").arg(detail));
    } else if (failed == 0) {
        showToast(QStringLiteral("success"),
                  trText("%1 notes imported.")
                      .arg(PersianDate::toPersianDigits(QString::number(result.imported))));
    } else {
        showToast(QStringLiteral("info"),
                  trText("%1 notes imported; %2 files failed.")
                      .arg(PersianDate::toPersianDigits(QString::number(result.imported)),
                           PersianDate::toPersianDigits(QString::number(failed))));
    }

    return { { QStringLiteral("imported"), result.imported },
             { QStringLiteral("failed"), failed },
             { QStringLiteral("errors"), result.errors.join(QLatin1Char('\n')) } };
}

bool ApplicationController::backupDatabase(const QUrl &fileUrl)
{
    if (!ensureSaved())
        return false;

    const QString path = fileUrl.toLocalFile();
    if (path.trimmed().isEmpty()) {
        showToast(QStringLiteral("error"), trText("The backup path is not valid."));
        return false;
    }

    QString error;
    if (!BackupService::backup(m_database, path, &error)) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    updateDatabaseInfo();
    showToast(QStringLiteral("success"), trText("Backup created successfully."));
    return true;
}

bool ApplicationController::restoreDatabase(const QUrl &fileUrl)
{
    if (!ensureSaved())
        return false;

    const QString path = fileUrl.toLocalFile();
    if (path.trimmed().isEmpty()) {
        showToast(QStringLiteral("error"), trText("The backup path is not valid."));
        return false;
    }

    m_editor->closeNote();

    QString error;
    const bool restored = BackupService::restore(m_database, path, &error);

    m_query.filter = NoteQuery::All;
    m_query.folderId = -1;
    m_query.search.clear();
    m_search.clear();
    m_folderName.clear();

    refreshAll();
    emit filterChanged();
    emit searchChanged();
    emit databaseInfoChanged();

    if (!restored) {
        showToast(QStringLiteral("error"), error);
        return false;
    }

    showToast(QStringLiteral("success"), trText("Backup restored successfully."));
    return true;
}

void ApplicationController::ensureCurrentNoteVisible()
{
    if (!m_editor->hasNote())
        return;

    Note note;
    QString error;
    if (!m_repository->get(m_editor->noteId(), &note, &error)) {
        m_editor->closeNote();
        return;
    }

    m_editor->updateMetadataFromNote(note);
    if (!noteMatchesCurrentFilter(note))
        m_editor->closeNote();
}

bool ApplicationController::noteMatchesCurrentFilter(const Note &note)
{
    switch (m_query.filter) {
    case NoteQuery::Trash:
        return note.trashed;
    case NoteQuery::Archived:
        return !note.trashed && note.archived;
    case NoteQuery::Favorites:
        return !note.trashed && !note.archived && note.favorite;
    case NoteQuery::Recent:
        return !note.trashed && !note.archived
            && note.modifiedAt >= QDateTime::currentDateTimeUtc().addDays(-7);
    case NoteQuery::Folder:
        return !note.trashed && !note.archived && note.folderId == m_query.folderId;
    case NoteQuery::All:
    default:
        return !note.trashed && !note.archived;
    }
}

void ApplicationController::updateEditorMetadata(int noteId)
{
    if (!m_editor->hasNote() || m_editor->noteId() != noteId)
        return;

    Note note;
    QString error;
    if (m_repository->get(noteId, &note, &error))
        m_editor->updateMetadataFromNote(note);
}

QString ApplicationController::folderNameFor(int folderId)
{
    Folder folder;
    QString error;
    if (m_folderRepository->get(folderId, &folder, &error))
        return folder.name;
    return trText("Folder");
}
