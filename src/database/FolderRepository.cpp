#include "database/FolderRepository.h"
#include "utils/Translation.h"

#include "database/DatabaseManager.h"
#include "utils/PersianDate.h"

#include <QColor>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>

namespace {

bool folderError(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

} // namespace

FolderRepository::FolderRepository(DatabaseManager *database)
    : m_database(database)
{
}

Folder FolderRepository::folderFromQuery(const QSqlQuery &query)
{
    const QSqlRecord record = query.record();
    auto value = [&query, &record](const char *name) {
        return query.value(record.indexOf(QString::fromLatin1(name)));
    };

    Folder folder;
    folder.id = value("id").toInt();
    folder.name = value("name").toString();
    const QColor color(value("color").toString());
    folder.color = color.isValid() ? color : QColor(QStringLiteral("#ffa430"));
    folder.sortOrder = value("sort_order").toInt();
    folder.noteCount = value("note_count").toInt();
    const QString createdAt = value("created_at").toString();
    folder.createdAt = QDateTime::fromString(createdAt, Qt::ISODateWithMs);
    if (!folder.createdAt.isValid())
        folder.createdAt = QDateTime::fromString(createdAt, Qt::ISODate);
    return folder;
}

QVector<Folder> FolderRepository::list(QString *error)
{
    if (error)
        error->clear();
    QVector<Folder> folders;
    if (!m_database || !m_database->isOpen()) {
        folderError(error, ModernNotes::trId("The database is not available."));
        return folders;
    }

    QSqlQuery query(m_database->database());
    if (!query.exec(QStringLiteral(
            "SELECT f.id, f.name, f.color, f.sort_order, f.created_at, "
            "(SELECT COUNT(*) FROM notes n WHERE n.folder_id = f.id "
            " AND n.is_trashed = 0 AND n.is_archived = 0) AS note_count "
            "FROM folders f ORDER BY f.sort_order ASC, f.name COLLATE NOCASE ASC"))) {
        folderError(error, ModernNotes::trId("Could not read folders: %1").arg(query.lastError().text()));
        return folders;
    }

    while (query.next())
        folders.append(folderFromQuery(query));
    return folders;
}

bool FolderRepository::get(int id, Folder *folder, QString *error)
{
    if (error)
        error->clear();
    if (!folder)
        return folderError(error, ModernNotes::trId("The destination is not valid."));
    if (!m_database || !m_database->isOpen())
        return folderError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "SELECT f.id, f.name, f.color, f.sort_order, f.created_at, "
        "(SELECT COUNT(*) FROM notes n WHERE n.folder_id = f.id "
        " AND n.is_trashed = 0 AND n.is_archived = 0) AS note_count "
        "FROM folders f WHERE f.id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return folderError(error, ModernNotes::trId("Could not read the folder: %1").arg(query.lastError().text()));
    if (!query.next())
        return folderError(error, ModernNotes::trId("Folder not found."));

    *folder = folderFromQuery(query);
    return true;
}

bool FolderRepository::nameExists(const QString &name, int exceptId, QString *error)
{
    QSqlQuery query(m_database->database());
    if (exceptId >= 0) {
        query.prepare(QStringLiteral("SELECT id FROM folders WHERE name = :name AND id != :id LIMIT 1"));
        query.bindValue(QStringLiteral(":id"), exceptId);
    } else {
        query.prepare(QStringLiteral("SELECT id FROM folders WHERE name = :name LIMIT 1"));
    }
    query.bindValue(QStringLiteral(":name"), name);

    if (!query.exec()) {
        folderError(error, ModernNotes::trId("Could not check the folder name: %1").arg(query.lastError().text()));
        return true;
    }
    return query.next();
}

int FolderRepository::create(const QString &name, const QColor &color, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen()) {
        folderError(error, ModernNotes::trId("The database is not available."));
        return -1;
    }

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        folderError(error, ModernNotes::trId("The folder name cannot be empty."));
        return -1;
    }
    if (trimmed.size() > 60) {
        folderError(error, ModernNotes::trId("The folder name is too long."));
        return -1;
    }
    if (nameExists(trimmed, -1, error)) {
        if (error && error->isEmpty())
            *error = ModernNotes::trId("A folder with this name already exists.");
        return -1;
    }

    const QColor safeColor = color.isValid() ? color : QColor(QStringLiteral("#ffa430"));
    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral(
        "INSERT INTO folders(name, color, sort_order, created_at) "
        "VALUES(:name, :color, COALESCE((SELECT MAX(sort_order) + 1 FROM folders), 0), :created)"));
    query.bindValue(QStringLiteral(":name"), trimmed);
    query.bindValue(QStringLiteral(":color"), safeColor.name(QColor::HexRgb));
    query.bindValue(QStringLiteral(":created"), PersianDate::isoNow());

    if (!query.exec()) {
        folderError(error, ModernNotes::trId("Could not create the folder: %1").arg(query.lastError().text()));
        return -1;
    }
    return query.lastInsertId().toInt();
}

bool FolderRepository::rename(int id, const QString &name, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return folderError(error, ModernNotes::trId("The database is not available."));

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return folderError(error, ModernNotes::trId("The folder name cannot be empty."));
    if (trimmed.size() > 60)
        return folderError(error, ModernNotes::trId("The folder name is too long."));
    if (nameExists(trimmed, id, error)) {
        if (error && error->isEmpty())
            *error = ModernNotes::trId("A folder with this name already exists.");
        return false;
    }

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral("UPDATE folders SET name = :name WHERE id = :id"));
    query.bindValue(QStringLiteral(":name"), trimmed);
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return folderError(error, ModernNotes::trId("Could not rename the folder: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return folderError(error, ModernNotes::trId("Folder not found."));
    return true;
}

bool FolderRepository::setColor(int id, const QColor &color, QString *error)
{
    if (error)
        error->clear();
    if (!color.isValid())
        return folderError(error, ModernNotes::trId("The selected color is not valid."));
    if (!m_database || !m_database->isOpen())
        return folderError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral("UPDATE folders SET color = :color WHERE id = :id"));
    query.bindValue(QStringLiteral(":color"), color.name(QColor::HexRgb));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return folderError(error, ModernNotes::trId("Could not change the folder color: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return folderError(error, ModernNotes::trId("Folder not found."));
    return true;
}

bool FolderRepository::remove(int id, QString *error)
{
    if (error)
        error->clear();
    if (!m_database || !m_database->isOpen())
        return folderError(error, ModernNotes::trId("The database is not available."));

    QSqlQuery query(m_database->database());
    query.prepare(QStringLiteral("DELETE FROM folders WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec())
        return folderError(error, ModernNotes::trId("Could not delete the folder: %1").arg(query.lastError().text()));
    if (query.numRowsAffected() == 0)
        return folderError(error, ModernNotes::trId("Folder not found."));
    return true;
}
