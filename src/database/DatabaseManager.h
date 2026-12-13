#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>

/**
 * Owns the single SQLite connection and applies versioned schema migrations.
 *
 * All repository objects borrow this connection; the connection is only ever
 * used from the GUI thread, which is exactly what Qt SQL expects.
 */
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool open(const QString &filePath, QString *error = nullptr);
    void close();
    bool isOpen() const;

    QSqlDatabase database() const;
    QString databasePath() const;
    qint64 fileSize() const;

    static QString defaultDatabasePath();
    static int latestSchemaVersion();

    /** Verify that a file is a readable ModernNotes database. */
    static bool validateDatabaseFile(const QString &filePath, QString *error = nullptr);

private:
    bool applyMigrations(QString *error);
    bool execute(const QString &sql, QString *error);

    QString m_connectionName;
    QString m_path;
    bool m_open = false;
};
