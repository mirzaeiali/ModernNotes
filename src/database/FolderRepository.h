#pragma once

#include <QString>
#include <QVector>

#include "models/Folder.h"

class DatabaseManager;
class QSqlQuery;

/**
 * Persistence for user-created folders.
 */
class FolderRepository
{
public:
    explicit FolderRepository(DatabaseManager *database);

    QVector<Folder> list(QString *error = nullptr);
    bool get(int id, Folder *folder, QString *error = nullptr);
    int create(const QString &name, const QColor &color, QString *error = nullptr);
    bool rename(int id, const QString &name, QString *error = nullptr);
    bool setColor(int id, const QColor &color, QString *error = nullptr);
    bool remove(int id, QString *error = nullptr);

private:
    static Folder folderFromQuery(const QSqlQuery &query);
    bool nameExists(const QString &name, int exceptId, QString *error);

    DatabaseManager *m_database = nullptr;
};
