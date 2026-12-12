#pragma once

#include <QHash>
#include <QString>
#include <QVector>

#include "models/Note.h"

class DatabaseManager;
class QSqlQuery;

struct NoteQuery
{
    enum Filter {
        All = 0,
        Favorites,
        Recent,
        Archived,
        Trash,
        Folder
    };

    enum Sort {
        ModifiedDesc = 0,
        ModifiedAsc,
        CreatedDesc,
        CreatedAsc,
        TitleAsc
    };

    Filter filter = All;
    int folderId = -1;
    QString search;
    Sort sort = ModifiedDesc;
};

struct NoteCounts
{
    int all = 0;
    int favorites = 0;
    int recent = 0;
    int archived = 0;
    int trash = 0;
};

/**
 * All SQL that touches notes lives here. UI code never sees SQL.
 */
class NoteRepository
{
public:
    explicit NoteRepository(DatabaseManager *database);

    QVector<Note> list(const NoteQuery &query, QString *error = nullptr);
    bool get(int id, Note *note, QString *error = nullptr);

    int create(int folderId, QString *error = nullptr);
    int insertImported(const QString &title,
                       const QString &contentHtml,
                       const QString &contentText,
                       int folderId,
                       QString *error = nullptr);
    bool updateContent(int id,
                       const QString &title,
                       const QString &contentHtml,
                       const QString &contentText,
                       QString *error = nullptr);

    bool setFavorite(int id, bool favorite, QString *error = nullptr);
    bool setArchived(int id, bool archived, QString *error = nullptr);
    bool setTrashed(int id, bool trashed, QString *error = nullptr);
    bool moveToFolder(int id, int folderId, QString *error = nullptr);
    bool deletePermanently(int id, QString *error = nullptr);
    int emptyTrash(QString *error = nullptr);

    NoteCounts counts(QString *error = nullptr);
    QHash<int, int> folderCounts(QString *error = nullptr);

private:
    bool setBoolean(int id, const QString &column, bool value, QString *error);
    static Note noteFromQuery(const QSqlQuery &query);

    DatabaseManager *m_database = nullptr;
};
