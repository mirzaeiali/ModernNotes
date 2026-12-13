#include "utils/TextUtils.h"
#include "utils/Translation.h"

#include <QFile>
#include <QFileInfo>
#include <QStringDecoder>

namespace TextUtils {

QString normalizePersian(const QString &value)
{
    QString result = value;
    result.replace(QChar(0x064A), QChar(0x06CC)); // Arabic yeh -> Persian yeh
    result.replace(QChar(0x0643), QChar(0x06A9)); // Arabic kaf -> Persian kaf
    result.replace(QChar(0x0629), QChar(0x0647)); // teh marbuta -> heh
    result.replace(QChar(0x06C0), QChar(0x0647)); // heh with yeh above -> heh
    result.remove(QChar(0x200C));                 // zero width non-joiner
    result.remove(QChar(0x200D));                 // zero width joiner
    result.remove(QChar(0x0640));                 // tatweel

    // Remove Arabic diacritics (harakat).
    for (char16_t code = 0x064B; code <= 0x0652; ++code)
        result.remove(QChar(code));

    return result.simplified();
}

QString escapeLikePattern(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('%'), QStringLiteral("\\%"));
    escaped.replace(QLatin1Char('_'), QStringLiteral("\\_"));
    return escaped;
}

QString escapeHtml(const QString &value)
{
    QString result = value;
    result.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
    result.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
    result.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
    result.replace(QLatin1Char('"'), QStringLiteral("&quot;"));
    return result;
}

QString fileExtension(const QString &path)
{
    return QFileInfo(path).suffix().toLower();
}

QString baseName(const QString &path)
{
    return QFileInfo(path).completeBaseName();
}

QString readTextFile(const QString &path, QString *error, bool *ok)
{
    if (ok)
        *ok = false;
    if (error)
        error->clear();

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = ModernNotes::trId("Could not open the file: %1").arg(file.errorString());
        return QString();
    }

    const QByteArray raw = file.readAll();
    if (raw.isEmpty()) {
        if (ok)
            *ok = true;
        return QString();
    }

    QString text;
    if (raw.startsWith("\xEF\xBB\xBF")) {
        QStringDecoder decoder(QStringDecoder::Utf8);
        text = decoder.decode(QByteArrayView(raw.constData() + 3, raw.size() - 3));
        if (decoder.hasError()) {
            if (error)
                *error = ModernNotes::trId("The file is not valid UTF-8.");
            return QString();
        }
    } else if (raw.startsWith("\xFF\xFE")) {
        QStringDecoder decoder(QStringDecoder::Utf16LE);
        text = decoder.decode(QByteArrayView(raw.constData() + 2, raw.size() - 2));
        if (decoder.hasError()) {
            if (error)
                *error = ModernNotes::trId("The file is not valid UTF-16.");
            return QString();
        }
    } else if (raw.startsWith("\xFE\xFF")) {
        QStringDecoder decoder(QStringDecoder::Utf16BE);
        text = decoder.decode(QByteArrayView(raw.constData() + 2, raw.size() - 2));
        if (decoder.hasError()) {
            if (error)
                *error = ModernNotes::trId("The file is not valid UTF-16.");
            return QString();
        }
    } else {
        QStringDecoder decoder(QStringDecoder::Utf8);
        text = decoder.decode(QByteArrayView(raw));
        if (decoder.hasError()) {
            // Persian Windows installations commonly use the legacy code page.
            text = QString::fromLocal8Bit(raw);
        }
    }

    // Normalise Windows and classic Mac line endings.
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    if (ok)
        *ok = true;
    return text;
}

bool writeTextFile(const QString &path, const QString &text, bool withBom, QString *error)
{
    if (error)
        error->clear();

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = ModernNotes::trId("Could not open the file for writing: %1").arg(file.errorString());
        return false;
    }

    QByteArray data;
    if (withBom)
        data.append("\xEF\xBB\xBF", 3);
    data.append(text.toUtf8());

    if (file.write(data) != data.size()) {
        if (error)
            *error = ModernNotes::trId("Could not finish writing the file: %1").arg(file.errorString());
        return false;
    }

    if (!file.flush()) {
        if (error)
            *error = ModernNotes::trId("Could not finish saving the file: %1").arg(file.errorString());
        return false;
    }
    return true;
}

QString stripMarkdownMarkers(const QString &line)
{
    QString value = line.trimmed();
    int index = 0;
    while (index < value.size() && (value.at(index) == QLatin1Char('#') || value.at(index) == QLatin1Char('>')))
        ++index;
    value = value.mid(index).trimmed();

    if (value.startsWith(QStringLiteral("- ")) || value.startsWith(QStringLiteral("* ")))
        value = value.mid(2).trimmed();

    // Remove simple inline emphasis markers for a clean title.
    value.remove(QStringLiteral("**"));
    value.remove(QStringLiteral("__"));
    value.remove(QStringLiteral("~~"));
    value.remove(QStringLiteral("`"));
    return value.trimmed();
}

} // namespace TextUtils
