#pragma once

#include <QColor>
#include <QDateTime>
#include <QString>

/**
 * A user-created category used to organise notes.
 */
struct Folder
{
    int id = -1;
    QString name;
    QColor color;
    int sortOrder = 0;
    int noteCount = 0;
    QDateTime createdAt;

    bool isValid() const { return id >= 0; }
};
