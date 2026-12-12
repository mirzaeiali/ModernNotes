#pragma once

#include <QString>

namespace TextUtils {

/** Normalise Persian variants so search is forgiving (ي/ك/ZWNJ/diacritics). */
QString normalizePersian(const QString &value);

/** Escape SQL LIKE wildcards using a backslash as escape character. */
QString escapeLikePattern(const QString &value);

QString escapeHtml(const QString &value);

QString fileExtension(const QString &path);

QString baseName(const QString &path);

/**
 * Read a text file and correctly decode UTF-8 (with or without BOM),
 * UTF-16 with a BOM, or fall back to the system's legacy code page.
 */
QString readTextFile(const QString &path, QString *error, bool *ok);

/** Write UTF-8, optionally with a BOM (useful for Windows text editors). */
bool writeTextFile(const QString &path, const QString &text, bool withBom, QString *error);

/** Strip Markdown syntax from a line; used to derive readable titles. */
QString stripMarkdownMarkers(const QString &line);

} // namespace TextUtils
