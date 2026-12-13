#pragma once

#include <QCoreApplication>
#include <QString>

namespace ModernNotes {

/**
 * Translate an id-based message.
 *
 * The catalog uses the English source text as the stable message id, the
 * same convention as ``qsTrId`` in QML, so the translation catalog is shared
 * between QML and C++.
 */
inline QString trId(const char *id)
{
    return QCoreApplication::translate("", id);
}

inline QString trId(const char *id, const char *disambiguation)
{
    return QCoreApplication::translate("", id, disambiguation);
}

} // namespace ModernNotes
