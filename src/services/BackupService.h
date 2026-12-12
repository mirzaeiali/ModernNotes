#pragma once

#include <QString>

class DatabaseManager;

/**
 * Consistent database backups using SQLite's VACUUM INTO, plus a safe restore
 * that validates the source and automatically rolls back on failure.
 */
class BackupService
{
public:
    static bool backup(DatabaseManager *database, const QString &destination, QString *error = nullptr);
    static bool restore(DatabaseManager *database, const QString &source, QString *error = nullptr);
};
