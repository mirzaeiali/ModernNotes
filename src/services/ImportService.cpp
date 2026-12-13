#include "services/ImportService.h"
#include "utils/Translation.h"

#include "database/NoteRepository.h"
#include "utils/TextUtils.h"

#include <QFileInfo>
#include <QFont>
#include <QRegularExpression>
#include <QScopedPointer>
#include <QTextDocument>
#include <QTextOption>

namespace {

QString firstMeaningfulLine(const QString &text)
{
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty())
            return trimmed;
    }
    return QString();
}

QString titleForMarkdown(const QString &text, const QString &fallback)
{
    const QStringList lines = text.split(QLatin1Char('\n'));
    static const QRegularExpression heading(QStringLiteral("^#{1,6}\\s+(.+)$"));
    for (const QString &line : lines) {
        const QRegularExpressionMatch match = heading.match(line.trimmed());
        if (match.hasMatch()) {
            const QString title = TextUtils::stripMarkdownMarkers(match.captured(1)).trimmed();
            if (!title.isEmpty())
                return title.left(120);
        }
    }

    const QString first = TextUtils::stripMarkdownMarkers(firstMeaningfulLine(text));
    if (!first.isEmpty())
        return first.left(120);
    return fallback.left(120);
}

QString titleForPlainText(const QString &text, const QString &fallback)
{
    const QString first = firstMeaningfulLine(text);
    if (!first.isEmpty())
        return first.left(120);
    return fallback.left(120);
}

QTextDocument *markdownDocument(const QString &markdown)
{
    auto *document = new QTextDocument;
    QFont font(QStringLiteral("Vazirmatn"));
    font.setPointSizeF(12.0);
    document->setDefaultFont(font);
    QTextOption option = document->defaultTextOption();
    option.setTextDirection(Qt::RightToLeft);
    document->setDefaultTextOption(option);
    document->setMarkdown(markdown, QTextDocument::MarkdownDialectGitHub);
    return document;
}

QTextDocument *plainDocument(const QString &text)
{
    auto *document = new QTextDocument;
    QFont font(QStringLiteral("Vazirmatn"));
    font.setPointSizeF(12.0);
    document->setDefaultFont(font);
    QTextOption option = document->defaultTextOption();
    option.setTextDirection(Qt::RightToLeft);
    document->setDefaultTextOption(option);
    document->setPlainText(text);
    return document;
}

} // namespace

ImportService::Result ImportService::importFiles(const QStringList &filePaths,
                                                  int folderId,
                                                  NoteRepository *repository)
{
    Result result;
    if (!repository) {
        result.errors.append(ModernNotes::trId("The database is not available."));
        return result;
    }

    for (const QString &path : filePaths) {
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile()) {
            result.errors.append(ModernNotes::trId("“%1” was not found.").arg(info.fileName()));
            continue;
        }

        QString readError;
        bool readOk = false;
        const QString text = TextUtils::readTextFile(path, &readError, &readOk);
        if (!readOk) {
            result.errors.append(ModernNotes::trId("Could not read “%1”: %2").arg(info.fileName(), readError));
            continue;
        }

        const QString extension = info.suffix().toLower();
        QScopedPointer<QTextDocument> document;
        QString title;

        if (extension == QStringLiteral("txt")) {
            document.reset(plainDocument(text));
            title = titleForPlainText(text, info.completeBaseName());
        } else if (extension == QStringLiteral("md") || extension == QStringLiteral("markdown")) {
            document.reset(markdownDocument(text));
            title = titleForMarkdown(text, info.completeBaseName());
        } else {
            result.errors.append(ModernNotes::trId("The “%1” extension is not supported. Only TXT and Markdown.").arg(extension));
            continue;
        }

        if (title.trimmed().isEmpty())
            title = ModernNotes::trId("Imported note");

        const QString html = document->toHtml();
        const QString plain = document->toPlainText();

        QString insertError;
        const int id = repository->insertImported(title, html, plain, folderId, &insertError);
        if (id < 0) {
            result.errors.append(ModernNotes::trId("Could not save “%1”: %2").arg(info.fileName(), insertError));
            continue;
        }

        ++result.imported;
        result.titles.append(title);
        if (result.firstNoteId < 0)
            result.firstNoteId = id;
    }

    return result;
}
