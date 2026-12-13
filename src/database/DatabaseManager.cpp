#include "database/DatabaseManager.h"
#include "utils/Translation.h"

#include "utils/PersianDate.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

namespace {
constexpr int kLatestSchemaVersion = 2;
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
    , m_connectionName(QStringLiteral("modernnotes_%1")
                           .arg(reinterpret_cast<quintptr>(this), 0, 16))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

QString DatabaseManager::defaultDatabasePath()
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty())
        directory = QDir::homePath() + QStringLiteral("/.modernnotes");
    return directory + QStringLiteral("/notes.db");
}

int DatabaseManager::latestSchemaVersion()
{
    return kLatestSchemaVersion;
}

bool DatabaseManager::open(const QString &filePath, QString *error)
{
    close();

    if (error)
        error->clear();

    const QFileInfo info(filePath);
    const QDir directory = info.absoluteDir();
    if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
        if (error)
            *error = ModernNotes::trId("Could not create the database folder: %1").arg(directory.absolutePath());
        return false;
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(filePath);
    db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=8000"));

    if (!db.open()) {
        if (error)
            *error = ModernNotes::trId("Could not open the database: %1").arg(db.lastError().text());
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }

    m_path = filePath;

    QString pragmaError;
    const QStringList pragmas = {
        QStringLiteral("PRAGMA foreign_keys = ON"),
        QStringLiteral("PRAGMA journal_mode = WAL"),
        QStringLiteral("PRAGMA synchronous = NORMAL"),
        QStringLiteral("PRAGMA temp_store = MEMORY")
    };
    for (const QString &pragma : pragmas) {
        if (!execute(pragma, &pragmaError)) {
            if (error)
                *error = ModernNotes::trId("Could not configure the database: %1").arg(pragmaError);
            db.close();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(m_connectionName);
            m_path.clear();
            return false;
        }
    }

    if (!applyMigrations(error)) {
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
        m_path.clear();
        return false;
    }

    m_open = true;
    return true;
}

void DatabaseManager::close()
{
    if (!m_connectionName.isEmpty()) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
            if (db.isValid() && db.isOpen())
                db.close();
        }
        if (QSqlDatabase::contains(m_connectionName))
            QSqlDatabase::removeDatabase(m_connectionName);
    }
    m_open = false;
}

bool DatabaseManager::isOpen() const
{
    if (!m_open)
        return false;
    const QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    return db.isValid() && db.isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

QString DatabaseManager::databasePath() const
{
    return m_path;
}

qint64 DatabaseManager::fileSize() const
{
    return QFileInfo(m_path).size();
}

bool DatabaseManager::execute(const QString &sql, QString *error)
{
    QSqlDatabase db = database();
    if (!db.isValid()) {
        if (error)
            *error = ModernNotes::trId("The database connection is not available.");
        return false;
    }

    QSqlQuery query(db);
    if (!query.exec(sql)) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::applyMigrations(QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    if (!execute(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS app_meta ("
            "  key TEXT PRIMARY KEY NOT NULL,"
            "  value TEXT NOT NULL"
            ")"), error)) {
        return fail(ModernNotes::trId("Could not create the metadata table: %1").arg(error ? *error : QString()));
    }

    int version = 0;
    {
        QSqlQuery query(database());
        if (!query.exec(QStringLiteral("SELECT value FROM app_meta WHERE key = 'schema_version'")))
            return fail(ModernNotes::trId("Could not read the database version: %1").arg(query.lastError().text()));
        if (query.next())
            version = query.value(0).toInt();
    }

    if (version > kLatestSchemaVersion) {
        return fail(ModernNotes::trId("The database version (%1) is newer than the supported version (%2).")
                        .arg(PersianDate::toPersianDigits(QString::number(version)),
                             PersianDate::toPersianDigits(QString::number(kLatestSchemaVersion))));
    }

    QSqlDatabase db = database();
    if (!db.transaction())
        return fail(ModernNotes::trId("Could not begin the migration transaction: %1").arg(db.lastError().text()));

    auto migrationFailed = [&](const QString &message) {
        db.rollback();
        return fail(message);
    };

    while (version < kLatestSchemaVersion) {
        const int nextVersion = version + 1;
        QSqlQuery query(db);

        if (nextVersion == 1) {
            const QStringList statements = {
                QStringLiteral(
                    "CREATE TABLE IF NOT EXISTS folders ("
                    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "  name TEXT NOT NULL,"
                    "  color TEXT NOT NULL DEFAULT '#ffa430',"
                    "  sort_order INTEGER NOT NULL DEFAULT 0,"
                    "  created_at TEXT NOT NULL"
                    ")"),
                QStringLiteral(
                    "CREATE TABLE IF NOT EXISTS notes ("
                    "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "  title TEXT NOT NULL DEFAULT '',"
                    "  content_html TEXT NOT NULL DEFAULT '',"
                    "  content_text TEXT NOT NULL DEFAULT '',"
                    "  folder_id INTEGER REFERENCES folders(id) ON DELETE SET NULL,"
                    "  is_favorite INTEGER NOT NULL DEFAULT 0,"
                    "  is_archived INTEGER NOT NULL DEFAULT 0,"
                    "  is_trashed INTEGER NOT NULL DEFAULT 0,"
                    "  created_at TEXT NOT NULL,"
                    "  modified_at TEXT NOT NULL,"
                    "  trashed_at TEXT"
                    ")")
            };

            for (const QString &statement : statements) {
                if (!query.exec(statement))
                    return migrationFailed(ModernNotes::trId("Could not create the notes table: %1").arg(query.lastError().text()));
            }
        } else if (nextVersion == 2) {
            const QStringList statements = {
                QStringLiteral("CREATE INDEX IF NOT EXISTS idx_notes_modified ON notes(modified_at DESC)"),
                QStringLiteral("CREATE INDEX IF NOT EXISTS idx_notes_created ON notes(created_at DESC)"),
                QStringLiteral("CREATE INDEX IF NOT EXISTS idx_notes_state ON notes(is_trashed, is_archived, is_favorite)"),
                QStringLiteral("CREATE INDEX IF NOT EXISTS idx_notes_folder ON notes(folder_id)")
            };
            for (const QString &statement : statements) {
                if (!query.exec(statement))
                    return migrationFailed(ModernNotes::trId("Could not create the database index: %1").arg(query.lastError().text()));
            }
        }

        query.prepare(QStringLiteral(
            "INSERT INTO app_meta(key, value) VALUES('schema_version', :version) "
            "ON CONFLICT(key) DO UPDATE SET value = excluded.value"));
        query.bindValue(QStringLiteral(":version"), QString::number(nextVersion));
        if (!query.exec())
            return migrationFailed(ModernNotes::trId("Could not store the database version: %1").arg(query.lastError().text()));

        version = nextVersion;
    }

    if (!db.commit())
        return fail(ModernNotes::trId("Could not commit the migration transaction: %1").arg(db.lastError().text()));

    QSqlQuery userVersion(database());
    userVersion.exec(QStringLiteral("PRAGMA user_version = %1").arg(kLatestSchemaVersion));
    return true;
}

bool DatabaseManager::validateDatabaseFile(const QString &filePath, QString *error)
{
    if (error)
        error->clear();

    if (!QFileInfo::exists(filePath)) {
        if (error)
            *error = ModernNotes::trId("The backup file was not found.");
        return false;
    }

    const QString connection = QStringLiteral("validate_%1")
                                   .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    bool valid = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection);
        db.setDatabaseName(filePath);
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY;QSQLITE_BUSY_TIMEOUT=3000"));
        if (!db.open()) {
            if (error)
                *error = ModernNotes::trId("Could not open the backup file: %1").arg(db.lastError().text());
        } else {
            QSqlQuery query(db);
            const bool queryOk = query.exec(QStringLiteral(
                "SELECT name FROM sqlite_master WHERE type='table' AND name IN ('notes','folders','app_meta')"));
            QStringList tables;
            while (query.next())
                tables.append(query.value(0).toString());

            if (!queryOk || tables.size() != 3) {
                if (error)
                    *error = ModernNotes::trId("This file is not a valid ModernNotes backup.");
            } else {
                int version = 0;
                QSqlQuery versionQuery(db);
                if (versionQuery.exec(QStringLiteral("SELECT value FROM app_meta WHERE key = 'schema_version'"))
                    && versionQuery.next()) {
                    version = versionQuery.value(0).toInt();
                }
                if (version > 0 && version <= kLatestSchemaVersion) {
                    valid = true;
                } else if (error) {
                    *error = ModernNotes::trId("This backup version is not supported.");
                }
            }
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(connection);
    return valid;
}
