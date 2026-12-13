#include "services/ExportService.h"
#include "utils/Translation.h"

#include "models/Note.h"
#include "utils/TextUtils.h"

#include <QColor>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QScopedPointer>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextOption>
#include <QUrl>

namespace {

QFont exportFont()
{
    QFont font(QStringLiteral("Vazirmatn"));
    font.setPointSizeF(12.0);
    return font;
}

QTextDocument *createDocument(const Note &note, QObject *parent = nullptr)
{
    auto *document = new QTextDocument(parent);
    document->setDefaultFont(exportFont());

    QTextOption option = document->defaultTextOption();
    option.setTextDirection(Qt::RightToLeft);
    document->setDefaultTextOption(option);

    if (!note.contentHtml.trimmed().isEmpty())
        document->setHtml(note.contentHtml);
    else
        document->setPlainText(note.contentText);
    return document;
}

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

QString safeFileTitle(const QString &title)
{
    QString value = title.trimmed();
    if (value.isEmpty())
        value = ModernNotes::trId("Untitled note");
    value.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("-"));
    value.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral("-"));
    if (value.size() > 80)
        value = value.left(80);
    return value;
}

} // namespace

ExportService::Format ExportService::formatFromString(const QString &format, bool *ok)
{
    const QString normalized = format.trimmed().toLower();
    if (ok)
        *ok = true;
    if (normalized == QStringLiteral("txt") || normalized == QStringLiteral("text"))
        return Format::Txt;
    if (normalized == QStringLiteral("md") || normalized == QStringLiteral("markdown"))
        return Format::Markdown;
    if (normalized == QStringLiteral("pdf"))
        return Format::Pdf;
    if (ok)
        *ok = false;
    return Format::Txt;
}

QString ExportService::suggestedFileName(const QString &title, Format format)
{
    QString extension;
    switch (format) {
    case Format::Markdown:
        extension = QStringLiteral(".md");
        break;
    case Format::Pdf:
        extension = QStringLiteral(".pdf");
        break;
    case Format::Txt:
    default:
        extension = QStringLiteral(".txt");
        break;
    }
    return safeFileTitle(title) + extension;
}

bool ExportService::exportNote(const Note &note,
                               const QString &filePath,
                               Format format,
                               QString *error)
{
    if (error)
        error->clear();

    if (filePath.trimmed().isEmpty())
        return fail(error, ModernNotes::trId("The export path is not valid."));

    const QFileInfo info(filePath);
    if (!info.absoluteDir().exists())
        return fail(error, ModernNotes::trId("The destination folder does not exist."));

    if (format == Format::Txt) {
        QString text;
        if (!note.title.trimmed().isEmpty())
            text = note.title.trimmed() + QStringLiteral("\n\n");
        QScopedPointer<QTextDocument> document(createDocument(note));
        text += document->toPlainText();
        if (!text.endsWith(QLatin1Char('\n')))
            text.append(QLatin1Char('\n'));
        return TextUtils::writeTextFile(filePath, text, true, error);
    }

    if (format == Format::Markdown) {
        QScopedPointer<QTextDocument> document(createDocument(note));
        QString markdown;
        if (!note.title.trimmed().isEmpty())
            markdown += QStringLiteral("# ") + note.title.trimmed() + QStringLiteral("\n\n");
        markdown += document->toMarkdown(QTextDocument::MarkdownDialectGitHub);
        if (!markdown.endsWith(QLatin1Char('\n')))
            markdown.append(QLatin1Char('\n'));
        return TextUtils::writeTextFile(filePath, markdown, false, error);
    }

    // PDF export.
    {
        QScopedPointer<QTextDocument> document(createDocument(note));

        if (!note.title.trimmed().isEmpty()) {
            QTextCursor cursor(document.data());
            cursor.movePosition(QTextCursor::Start);

            QTextBlockFormat titleBlock;
            titleBlock.setAlignment(Qt::AlignRight);
            titleBlock.setBottomMargin(10);
            cursor.insertBlock(titleBlock);

            QTextCharFormat titleFormat;
            titleFormat.setFontFamilies({ QStringLiteral("Vazirmatn") });
            titleFormat.setFontPointSize(21);
            titleFormat.setFontWeight(QFont::Bold);
            titleFormat.setForeground(QColor(QStringLiteral("#171719")));
            cursor.insertText(note.title.trimmed(), titleFormat);

            QTextBlockFormat spacer;
            spacer.setBottomMargin(4);
            cursor.insertBlock(spacer);

            QTextCharFormat bodyFormat;
            bodyFormat.setFontFamilies({ QStringLiteral("Vazirmatn") });
            bodyFormat.setFontPointSize(11.5);
            bodyFormat.setForeground(QColor(QStringLiteral("#26262a")));
            cursor.setCharFormat(bodyFormat);
        }

        QPdfWriter writer(filePath);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(18, 18, 18, 18), QPageLayout::Millimeter);
        writer.setResolution(300);
        writer.setTitle(note.displayTitle());
        writer.setCreator(QStringLiteral("ModernNotes"));

        document->print(&writer);
    }

    if (!QFileInfo::exists(filePath) || QFileInfo(filePath).size() <= 0)
        return fail(error, ModernNotes::trId("Could not create the PDF file."));

    return true;
}
