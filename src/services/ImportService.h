#pragma once

#include <QString>
#include <QStringList>

class NoteRepository;

/**
 * Import plain text and Markdown files as new notes (UTF-8 aware).
 */
class ImportService
{
public:
    struct Result
    {
        int imported = 0;
        int firstNoteId = -1;
        QStringList titles;
        QStringList errors;
    };

    static Result importFiles(const QStringList &filePaths,
                              int folderId,
                              NoteRepository *repository);
};
