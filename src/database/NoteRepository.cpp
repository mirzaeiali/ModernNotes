#include "database/NoteRepository.h"
#include "utils/Translation.h"

#include "database/DatabaseManager.h"
#include "utils/PersianDate.h"
#include "utils/TextUtils.h"

#include <QColor>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>

namespace {

QDateTime parseDate(const QVariant &value)
{
    const QString text = value.toString();
    QDateTime date = QDateTime::fromString(text, Qt::ISODateWithMs);
    if (!date.isValid())
        date = QDateTime::fromString(text, Qt::ISODate);
    return date;
}

QVariant optionalFolder(int folderId)
{
    if (folderId < 0)
        return QVariant();
    return QVariant(folderId);
}

QString normalizedColumn(const QString &column)
{
    return QStringLiteral(
               "REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(%1, 'ي', 'ی'), 'ك', 'ک'), 'ة', 'ه'), '%2', ''), ' ', ' ')")
        .arg(column, QString(QChar(0x200C)));
}

QString filterExpression(NoteQuery::Filter filter)
{
    switch (filter) {
    case NoteQuery::Favorites:
        return QStringLiteral("n.is_trashed = 0 AND n.is_archived = 0 AND n.is_favorite = 1");
    case NoteQuery::Recent:
        return QStringLiteral("n.is_trashed = 0 AND n.is_archived = 0 AND n.modified_at >= :recent");
    case NoteQuery::Archived:
        return QStringLiteral("n.is_trashed = 0 AND n.is_archived = 1");
    case NoteQuery::Trash:
        return QStringLiteral("n.is_trashed = 1");
    case NoteQuery::Folder:
        return QStringLiteral("n.is_trashed = 0 AND n.is_archived = 0 AND n.folder_id = :folder");
    case NoteQuery::All:
    default:
        return QStringLiteral("n.is_trashed = 0 AND n.is_archived = 0");
    }
}

QString sortExpression(NoteQuery::Sort sort)
{
    switch (sort) {
    case NoteQuery::ModifiedAsc:
        return QStringLiteral("n.modified_at ASC, n.id ASC");
    case NoteQuery::CreatedDesc:
        return QStringLiteral("n.created_at DESC, n.id DESC");
    case NoteQuery::CreatedAsc:
        return QStringLiteral("n.created_at ASC, n.id ASC");
    case NoteQuery::TitleAsc:
        return QStringLiteral("n.title COLLATE NOCASE ASC, n.modified_at DESC");
    case NoteQuery::ModifiedDesc:
    default:
        return QStringLiteral("n.modified_at DESC, n.id DESC");
    }
}

QString selectColumns(bool includeHtml)
{
    QString columns = QStringLiteral(
        "n.id, n.title, n.folder_id, n.is_favorite, n.is_archived, n.is_trashed, "
        "n.content_text, n.created_at, n.modified_at, n.trashed_at, "
        "COALESCE(f.name, '') AS folder_name, COALESCE(f.color, '') AS folder_color");
    if (includeHtml)
        columns.prepend(QStringLiteral("n.content_html, "));
    return columns;
}

bool assignError(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

} // namespace

NoteRepository::NoteRepository(DatabaseManager *database)
    : m_database(database)
{
}

Note NoteRepository::noteFromQuery(const QSqlQuery &query)
{
    const QSqlRecord record = query.record();
    auto value = [&query, &record](const char *name) {
        return query.value(record.indexOf(QString::fromLatin1(name)));
    };

    Note note;
    note.id = value("id").toInt();
    note.title = value("title").toString();
    if (record.indexOf(QStringLiteral("content_html")) >= 0)
        note.contentHtml = value("content_html").toString();
    note.contentText = value("content_text").toString();

    const QVariant folderValue = value("folder_id");
    note.folderId = folderValue.isNull() ? -1 : folderValue.toInt();
    note.folderName = value("folder_name").toString();
    const QColor folderColor(value("folder_color").toString());
    note.folderColor = folderColor.isValid() ? folderColor : QColor(QStringLiteral("#ffa430"));

    note.favorite = value("is_favorite").toInt() != 0;
    note.archived = value("is_archived").toInt() != 0;
    note.trashed = value("is_trashed").toInt() != 0;
    note.createdAt = parseDate(value("created_at"));
    note.modifiedAt = parseDate(value("modified_at"));
    note.trashedAt = parseDate(value("trashed_at"));
    return note;
}

QVector<Note> NoteRepository::list(const NoteQuery &request, QString *error)
{
    if (error)
        error->clear();

    QVector<Note> notes;
    if (!m_database || !m_database->isOpen()) {
        assignError(error, ModernNotes::trId("The database is not available."));
        return notes;
    }

    QStringList clauses;
    clauses.append(filterExpression(request.filter));

    const QString search = request.search.trimmed();
    if (!search.isEmpty()) {
        clauses.append(QStringLiteral(
            "(%1 LIKE :patternTitle ESCAPE '\\' OR %2 LIKE :patternText ESCAPE '\\')")
                           .arg(normalizedColumn(QStringLiteral("n.title")),
                                normalizedColumn(QStringLiteral("n.content_text"))));
    }

    const QString sql = QStringLiteral(
        "SELECT %1 FROM notes n LEFT JOIN folders f ON f.id = n.folder_id "
        "WHERE %2 ORDER BY %3")
                            .arg(selectColumns(false), clauses.join(QStringLiteral(" AND ")),
                                 sortExpression(request.sort));

    QSqlQuery query(m_database->database());
    if (!query.prepare(sql)) {
        assignError(error, ModernNotes::trId("Could not prepare the search: %1").arg(query.lastError().text()));
        return notes;
    }

    if (request.filter == NoteQuery::Recent)
        query.bindValue(QStringLiteral(":recent"),
                        QDateTime::currentDateTimeUtc().addDays(-7).toString(Qt::ISODateWithMs));
    if (request.filter == NoteQuery::Folder)
        query.bindValue(QStringLiteral(":folder"), request.folderId);
    if (!search.isEmpty()) {
        const QString pattern =
            QStringLiteral("%") + TextUtils::escapeLikePattern(TextUtils::normalizePersian(search))
            + QStringLiteral("%");
        query.bindValue(QStringLiteral(":patternTitle"), pattern);
        query.bindValue(QStringLiteral(":patternText"), pattern);
    }

    if (!query.exec()) {
        assignError(error, ModernNotes::trId("Could not read notes: %1").arg(query.lastError().text()));
        return notes;
    }

    notes.reserve(64);
    while (query.next())
        notes.append(noteFromQuery(query));
    return notes;
}

bool NoteRepository::get(int id, Note *note, QString *error)
{
    if (error)
        error->clear();
    if (!note)
        return assignError(error, ModernNotes::trId("The destination is not valid."));
    if (!m_database || !m_database->isOpen())
        return assignError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "SELECT %1 FROM notes n LEFT JOIN folders f ON f.id = n.folder_id WHERE n.id = :id")
                      .arg(selectColumns(true)));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return assignError(error, ModernNotes::trId("Could not read the note: %1").arg(query.lastError().text()));
    if (!query.next())
        return assignError(error, ModernNotes::trId("Note not found."));

    *note = noteFromQuery(query);
    return true;
}

int NoteRepository::create(int folderId, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen()) {
        assignError(error, ModernNotes::trId("The database is not available."));
        return -1;
    }

    const QString now = PersianDate::isoNow();
    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "INSERT INTO notes(title, content_html, content_text, folder_id, created_at, modified_at) "
        "VALUES('', '', '', :folder, :created, :modified)"));
    query.bindValue(QStringLiteral(":folder"), optionalFolder(folderId));
    query.bindValue(QStringLiteral(":created"), now);
    query.bindValue(QStringLiteral(":modified"), now);

    if (!query.exec()) {
        assignError(error, ModernNotes::trId("Could not create the note: %1").arg(query.lastError().text()));
        return -1;
    }

    const int id = query.lastInsertId().toInt();
    if (id <= 0) {
        assignError(error, ModernNotes::trId("The new note ID was not returned."));
        return -1;
    }
    return id;
}

int NoteRepository::insertImported(const QString &title,
                                   const QString &contentHtml,
                                   const QString &contentText,
                                   int folderId,
                                   QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen()) {
        assignError(error, ModernNotes::trId("The database is not available."));
        return -1;
    }

    const QString now = PersianDate::isoNow();
    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "INSERT INTO notes(title, content_html, content_text, folder_id, created_at, modified_at) "
        "VALUES(:title, :html, :text, :folder, :created, :modified)"));
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":html"), contentHtml);
    query.bindValue(QStringLiteral(":text"), contentText);
    query.bindValue(QStringLiteral(":folder"), optionalFolder(folderId));
    query.bindValue(QStringLiteral(":created"), now);
    query.bindValue(QStringLiteral(":modified"), now);

    if (!query.exec()) {
        assignError(error, ModernNotes::trId("Could not import the note: %1").arg(query.lastError().text()));
        return -1;
    }
    return query.lastInsertId().toInt();
}

bool NoteRepository::updateContent(int id,
                                   const QString &title,
                                   const QString &contentHtml,
                                   const QString &contentText,
                                   QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return assignError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "UPDATE notes SET title = :title, content_html = :html, content_text = :text, "
        "modified_at = :modified WHERE id = :id"));
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":html"), contentHtml);
    query.bindValue(QStringLiteral(":text"), contentText);
    query.bindValue(QStringLiteral(":modified"), PersianDate::isoNow());
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return assignError(error, ModernNotes::trId("Could not save the note: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return assignError(error, ModernNotes::trId("Note not found."));
    return true;
}

bool NoteRepository::setBoolean(int id, const QString &column, bool value, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return assignError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral("UPDATE notes SET %1 = :value WHERE id = :id").arg(column));
    query.bindValue(QStringLiteral(":value"), value ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return assignError(error, ModernNotes::trId("Could not update the note: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return assignError(error, ModernNotes::trId("Note not found."));
    return true;
}

bool NoteRepository::setFavorite(int id, bool favorite, QString *error)
{
    return setBoolean(id, QStringLiteral("is_favorite"), favorite, error);
}

bool NoteRepository::setArchived(int id, bool archived, QString *error)
{
    return setBoolean(id, QStringLiteral("is_archived"), archived, error);
}

bool NoteRepository::setTrashed(int id, bool trashed, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return assignError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "UPDATE notes SET is_trashed = :trashed, trashed_at = :trashedAt WHERE id = :id"));
    query.bindValue(QStringLiteral(":trashed"), trashed ? 1 : 0);
    query.bindValue(QStringLiteral(":trashedAt"),
                    trashed ? QVariant(PersianDate::isoNow()) : QVariant());
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return assignError(error, ModernNotes::trId("Could not update the trash: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return assignError(error, ModernNotes::trId("Note not found."));
    return true;
}

bool NoteRepository::moveToFolder(int id, int folderId, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return assignError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral("UPDATE notes SET folder_id = :folder WHERE id = :id"));
    query.bindValue(QStringLiteral(":folder"), optionalFolder(folderId));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return assignError(error, ModernNotes::trId("Could not move the note: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return assignError(error, ModernNotes::trId("Note not found."));
    return true;
}

bool NoteRepository::deletePermanently(int id, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return assignError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral("DELETE FROM notes WHERE id = :id AND is_trashed = 1"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return assignError(error, ModernNotes::trId("Could not permanently delete: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return assignError(error, ModernNotes::trId("The note was not found in the trash."));
    return true;
}

int NoteRepository::emptyTrash(QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen()) {
        assignError(error, ModernNotes::trId("The database is not available."));
        return -1;
    }

    QSqlQuery query(m_database->database());
    if (!query.exec(QStringLiteral("DELETE FROM notes WHERE is_trashed = 1"))) {
        assignError(error, ModernNotes::trId("Could not empty the trash: %1").arg(query.lastError().text()));
        return -1;
    }
    return query.numRowsAffected();
}

NoteCounts NoteRepository::counts(QString *error)
{
    if (error)
        error->clear();
    NoteCounts result;
    if (!m_database || !m_database->isOpen()) {
        assignError(error, ModernNotes::trId("The database is not available."));
        return result;
    }

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "SELECT "
        "COALESCE(SUM(CASE WHEN is_trashed = 0 AND is_archived = 0 THEN 1 ELSE 0 END), 0), "
        "COALESCE(SUM(CASE WHEN is_trashed = 0 AND is_archived = 0 AND is_favorite = 1 THEN 1 ELSE 0 END), 0), "
        "COALESCE(SUM(CASE WHEN is_trashed = 0 AND is_archived = 0 AND modified_at >= :recent THEN 1 ELSE 0 END), 0), "
        "COALESCE(SUM(CASE WHEN is_trashed = 0 AND is_archived = 1 THEN 1 ELSE 0 END), 0), "
        "COALESCE(SUM(CASE WHEN is_trashed = 1 THEN 1 ELSE 0 END), 0) "
        "FROM notes"));
    query.bindValue(QStringLiteral(":recent"),
                    QDateTime::currentDateTimeUtc().addDays(-7).toString(Qt::ISODateWithMs));

    if (!query.exec() || !query.next()) {
        assignError(error, ModernNotes::trId("Could not count notes: %1").arg(query.lastError().text()));
        return result;
    }

    result.all = query.value(0).toInt();
    result.favorites = query.value(1).toInt();
    result.recent = query.value(2).toInt();
    result.archived = query.value(3).toInt();
    result.trash = query.value(4).toInt();
    return result;
}

QHash<int, int> NoteRepository::folderCounts(QString *error)
{
    if (error)
        error->clear();
    QHash<int, int> result;
    if (!m_database || !m_database->isOpen()) {
        assignError(error, ModernNotes::trId("The database is not available."));
        return result;
    }

    QSqlQuery query(m_database->database());
    if (!query.exec(QStringLiteral(
            "SELECT folder_id, COUNT(*) FROM notes "
            "WHERE folder_id IS NOT NULL AND is_trashed = 0 AND is_archived = 0 GROUP BY folder_id"))) {
        assignError(error, ModernNotes::trId("Could not count folders: %1").arg(query.lastError().text()));
        return result;
    }

    while (query.next())
        result.insert(query.value(0).toInt(), query.value(1).toInt());
    return result;
}
