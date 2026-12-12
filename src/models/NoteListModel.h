#pragma once

#include <QAbstractListModel>
#include <QVector>

#include "database/NoteRepository.h"

/**
 * List model consumed directly by the notes panel in QML.
 * Every mutation goes through the repository; this class only formats data.
 */
class LocalizationManager;

class NoteListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        NoteIdRole = Qt::UserRole + 1,
        TitleRole,
        DisplayTitleRole,
        PreviewRole,
        ModifiedLabelRole,
        ModifiedFullRole,
        CreatedLabelRole,
        FavoriteRole,
        ArchivedRole,
        TrashedRole,
        FolderIdRole,
        FolderNameRole,
        FolderColorRole,
        HasFolderRole
    };

    explicit NoteListModel(NoteRepository *repository,
                           LocalizationManager *localization = nullptr,
                           QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    const NoteQuery &query() const;
    QString lastError() const;

    bool setQuery(const NoteQuery &query);
    bool refresh();
    bool refreshNote(int noteId);

    /** Index of a note in the current model, or -1. */
    int rowForNote(int noteId) const;

signals:
    void countChanged();
    void lastErrorChanged();

private:
    bool matchesQuery(const Note &note) const;
    static bool recentEnough(const Note &note);

    NoteRepository *m_repository = nullptr;
    LocalizationManager *m_localization = nullptr;
    NoteQuery m_query;
    QVector<Note> m_notes;
    QString m_lastError;
};
