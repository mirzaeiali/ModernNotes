#pragma once

#include <QAbstractListModel>
#include <QVector>

#include "models/Folder.h"

class FolderRepository;

/**
 * Sidebar folder model, including live note counts.
 */
class FolderListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        FolderIdRole = Qt::UserRole + 1,
        NameRole,
        ColorRole,
        NoteCountRole
    };

    explicit FolderListModel(FolderRepository *repository, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;

    bool refresh();

signals:
    void countChanged();

private:
    FolderRepository *m_repository = nullptr;
    QVector<Folder> m_folders;
};
