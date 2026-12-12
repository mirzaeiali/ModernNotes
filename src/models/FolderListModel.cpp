#include "models/FolderListModel.h"

#include "database/FolderRepository.h"

#include <QColor>

FolderListModel::FolderListModel(FolderRepository *repository, QObject *parent)
    : QAbstractListModel(parent)
    , m_repository(repository)
{
}

int FolderListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_folders.size();
}

int FolderListModel::count() const
{
    return m_folders.size();
}

QVariant FolderListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_folders.size())
        return QVariant();

    const Folder &folder = m_folders.at(index.row());
    switch (role) {
    case FolderIdRole:
        return folder.id;
    case NameRole:
        return folder.name;
    case ColorRole:
        return folder.color.name(QColor::HexRgb);
    case NoteCountRole:
        return folder.noteCount;
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> FolderListModel::roleNames() const
{
    return {
        { FolderIdRole, QByteArrayLiteral("folderId") },
        { NameRole, QByteArrayLiteral("name") },
        { ColorRole, QByteArrayLiteral("folderColor") },
        { NoteCountRole, QByteArrayLiteral("noteCount") }
    };
}

bool FolderListModel::refresh()
{
    if (!m_repository)
        return false;

    QString error;
    QVector<Folder> folders = m_repository->list(&error);
    if (!error.isEmpty())
        return false;

    const int oldCount = m_folders.size();
    beginResetModel();
    m_folders = std::move(folders);
    endResetModel();

    if (oldCount != m_folders.size())
        emit countChanged();
    return true;
}
