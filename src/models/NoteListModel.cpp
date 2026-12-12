#include "models/NoteListModel.h"

#include "localization/LocalizationManager.h"
#include "utils/PersianDate.h"
#include "utils/TextUtils.h"

#include <QColor>

NoteListModel::NoteListModel(NoteRepository *repository,
                             LocalizationManager *localization,
                             QObject *parent)
    : QAbstractListModel(parent)
    , m_repository(repository)
    , m_localization(localization)
{
    if (m_localization) {
        connect(m_localization, &LocalizationManager::retranslate, this, [this]() {
            if (!m_notes.isEmpty())
                emit dataChanged(index(0, 0), index(m_notes.size() - 1, 0));
        });
    }
}

int NoteListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_notes.size();
}

int NoteListModel::count() const
{
    return m_notes.size();
}

const NoteQuery &NoteListModel::query() const
{
    return m_query;
}

QString NoteListModel::lastError() const
{
    return m_lastError;
}

QVariant NoteListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_notes.size())
        return QVariant();

    const Note &note = m_notes.at(index.row());
    switch (role) {
    case NoteIdRole:
        return note.id;
    case TitleRole:
        return note.title;
    case DisplayTitleRole:
        return note.displayTitle();
    case PreviewRole:
        return note.previewText();
    case ModifiedLabelRole:
        return m_localization ? m_localization->relativeLabel(note.modifiedAt)
                              : PersianDate::relativeLabel(note.modifiedAt);
    case ModifiedFullRole:
        return m_localization ? m_localization->formatDateTime(note.modifiedAt)
                              : PersianDate::fullDate(note.modifiedAt);
    case CreatedLabelRole:
        return m_localization ? m_localization->formatShortDate(note.createdAt)
                              : PersianDate::shortDate(note.createdAt);
    case FavoriteRole:
        return note.favorite;
    case ArchivedRole:
        return note.archived;
    case TrashedRole:
        return note.trashed;
    case FolderIdRole:
        return note.folderId;
    case FolderNameRole:
        return note.folderName;
    case FolderColorRole:
        return note.folderColor.name(QColor::HexRgb);
    case HasFolderRole:
        return note.hasFolder() && !note.folderName.isEmpty();
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> NoteListModel::roleNames() const
{
    return {
        { NoteIdRole, QByteArrayLiteral("noteId") },
        { TitleRole, QByteArrayLiteral("title") },
        { DisplayTitleRole, QByteArrayLiteral("displayTitle") },
        { PreviewRole, QByteArrayLiteral("preview") },
        { ModifiedLabelRole, QByteArrayLiteral("modifiedLabel") },
        { ModifiedFullRole, QByteArrayLiteral("modifiedFull") },
        { CreatedLabelRole, QByteArrayLiteral("createdLabel") },
        { FavoriteRole, QByteArrayLiteral("favorite") },
        { ArchivedRole, QByteArrayLiteral("archived") },
        { TrashedRole, QByteArrayLiteral("trashed") },
        { FolderIdRole, QByteArrayLiteral("folderId") },
        { FolderNameRole, QByteArrayLiteral("folderName") },
        { FolderColorRole, QByteArrayLiteral("folderColor") },
        { HasFolderRole, QByteArrayLiteral("hasFolder") }
    };
}

bool NoteListModel::setQuery(const NoteQuery &query)
{
    m_query = query;
    return refresh();
}

bool NoteListModel::refresh()
{
    if (!m_repository)
        return false;

    QString error;
    QVector<Note> notes = m_repository->list(m_query, &error);
    if (!error.isEmpty()) {
        m_lastError = error;
        emit lastErrorChanged();
        return false;
    }

    const int oldCount = m_notes.size();
    beginResetModel();
    m_notes = std::move(notes);
    endResetModel();

    if (m_lastError != error) {
        m_lastError = error;
        emit lastErrorChanged();
    }
    if (oldCount != m_notes.size())
        emit countChanged();
    return true;
}

bool NoteListModel::refreshNote(int noteId)
{
    if (!m_repository)
        return false;

    Note note;
    QString error;
    if (!m_repository->get(noteId, &note, &error)) {
        // The note may have been deleted; fall back to a complete refresh.
        return refresh();
    }

    if (!matchesQuery(note))
        return refresh();

    const int row = rowForNote(noteId);
    if (row < 0)
        return refresh();

    m_notes[row] = note;
    emit dataChanged(index(row, 0), index(row, 0));
    return true;
}

int NoteListModel::rowForNote(int noteId) const
{
    for (int row = 0; row < m_notes.size(); ++row) {
        if (m_notes.at(row).id == noteId)
            return row;
    }
    return -1;
}

bool NoteListModel::recentEnough(const Note &note)
{
    return note.modifiedAt >= QDateTime::currentDateTimeUtc().addDays(-7);
}

bool NoteListModel::matchesQuery(const Note &note) const
{
    switch (m_query.filter) {
    case NoteQuery::Trash:
        if (!note.trashed)
            return false;
        break;
    case NoteQuery::Archived:
        if (note.trashed || !note.archived)
            return false;
        break;
    case NoteQuery::Favorites:
        if (note.trashed || note.archived || !note.favorite)
            return false;
        break;
    case NoteQuery::Recent:
        if (note.trashed || note.archived || !recentEnough(note))
            return false;
        break;
    case NoteQuery::Folder:
        if (note.trashed || note.archived || note.folderId != m_query.folderId)
            return false;
        break;
    case NoteQuery::All:
    default:
        if (note.trashed || note.archived)
            return false;
        break;
    }

    const QString search = m_query.search.trimmed();
    if (search.isEmpty())
        return true;

    const QString normalizedSearch = TextUtils::normalizePersian(search);
    const QString normalizedTitle = TextUtils::normalizePersian(note.title);
    const QString normalizedText = TextUtils::normalizePersian(note.contentText);
    return normalizedTitle.contains(normalizedSearch, Qt::CaseInsensitive)
        || normalizedText.contains(normalizedSearch, Qt::CaseInsensitive);
}
