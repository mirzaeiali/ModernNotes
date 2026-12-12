#pragma once

#include <QString>

struct Note;

/**
 * Stateless note export to TXT, Markdown and PDF.
 */
class ExportService
{
public:
    enum class Format {
        Txt,
        Markdown,
        Pdf
    };

    static bool exportNote(const Note &note,
                           const QString &filePath,
                           Format format,
                           QString *error = nullptr);

    static Format formatFromString(const QString &format, bool *ok = nullptr);
    static QString suggestedFileName(const QString &title, Format format);
};
