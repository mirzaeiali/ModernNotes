#include "services/BackupService.h"
#include "utils/Translation.h"

#include "database/DatabaseManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

namespace {

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

QString quotedPath(const QString &path)
{
    QString escaped = path;
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    return QStringLiteral("'%1'").arg(escaped);
}

void removeSidecarFiles(const QString &databasePath)
{
    QFile::remove(databasePath + QStringLiteral("-wal"));
    QFile::remove(databasePath + QStringLiteral("-shm"));
    QFile::remove(databasePath + QStringLiteral("-journal"));
}

} // namespace

bool BackupService::backup(DatabaseManager *database, const QString &destination, QString *error)
{
    if (error)
        error->clear();
    if (!database || !database->isOpen())
        return fail(error, ModernNotes::trId("The database is not available."));
    if (destination.trimmed().isEmpty())
        return fail(error, ModernNotes::trId("The backup path is not valid."));

    const QFileInfo destinationInfo(destination);
    if (!destinationInfo.absoluteDir().exists())
        return fail(error, ModernNotes::trId("The destination folder does not exist."));
    if (destinationInfo.absoluteFilePath() == QFileInfo(database->databasePath()).absoluteFilePath())
        return fail(error, ModernNotes::trId("The backup file cannot be the database file itself."));

    if (QFileInfo::exists(destination)) {
        if (!QFile::remove(destination))
            return fail(error, ModernNotes::trId("The previous backup file was not removed."));
    }

    QSqlQuery query(database->database());
    if (!query.exec(QStringLiteral("VACUUM INTO %1").arg(quotedPath(destinationInfo.absoluteFilePath())))) {
        return fail(error, ModernNotes::trId("Could not create the backup: %1").arg(query.lastError().text()));
    }

    if (!QFileInfo::exists(destination) || QFileInfo(destination).size() <= 0)
        return fail(error, ModernNotes::trId("The backup file was not created."));

    return true;
}

bool BackupService::restore(DatabaseManager *database, const QString &source, QString *error)
{
    if (error)
        error->clear();
    if (!database || !database->isOpen())
        return fail(error, ModernNotes::trId("The database is not available."));

    const QFileInfo sourceInfo(source);
    if (!sourceInfo.exists() || !sourceInfo.isFile())
        return fail(error, ModernNotes::trId("The backup file was not found."));

    const QString databasePath = database->databasePath();
    if (sourceInfo.absoluteFilePath() == QFileInfo(databasePath).absoluteFilePath())
        return fail(error, ModernNotes::trId("The selected file is the current database."));

    QString validationError;
    if (!DatabaseManager::validateDatabaseFile(sourceInfo.absoluteFilePath(), &validationError))
        return fail(error, validationError);

    const QString safetyPath = databasePath + QStringLiteral(".pre-restore");
    QFile::remove(safetyPath);

    database->close();
    removeSidecarFiles(databasePath);

    if (QFileInfo::exists(databasePath)) {
        if (!QFile::copy(databasePath, safetyPath)) {
            database->open(databasePath);
            return fail(error, ModernNotes::trId("Could not create a safety copy before restoring."));
        }
        QFile::remove(databasePath);
    }

    if (!QFile::copy(sourceInfo.absoluteFilePath(), databasePath)) {
        if (QFileInfo::exists(safetyPath))
            QFile::copy(safetyPath, databasePath);
        database->open(databasePath);
        return fail(error, ModernNotes::trId("Could not copy the backup file."));
    }

    QString openError;
    if (!database->open(databasePath, &openError)) {
        QFile::remove(databasePath);
        if (QFileInfo::exists(safetyPath))
            QFile::copy(safetyPath, databasePath);
        database->open(databasePath);
        return fail(error, ModernNotes::trId("Could not open the restored database: %1").arg(openError));
    }

    QFile::remove(safetyPath);
    return true;
}
