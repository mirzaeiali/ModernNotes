#include "services/RichTextFormatter.h"

#include <QFont>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextListFormat>

namespace {

constexpr double kBodyPointSize = 12.5;
constexpr double kHeading1PointSize = 21.0;
constexpr double kHeading2PointSize = 17.0;
constexpr double kHeading3PointSize = 14.5;
constexpr double kHeading3Threshold = 13.6;
constexpr double kHeading2Threshold = 15.8;
constexpr double kHeading1Threshold = 19.0;

struct BlockInfo
{
    int number = 0;
    int position = 0;
    int length = 1;
    double pointSize = kBodyPointSize;
};

int maximumPosition(QTextDocument *document)
{
    return qMax(0, document->characterCount() - 1);
}

int clampPosition(QTextDocument *document, int position)
{
    return qBound(0, position, maximumPosition(document));
}

QTextCursor makeSelection(QTextDocument *document,
                         int selectionStart,
                         int selectionEnd,
                         int cursorPosition)
{
    QTextCursor cursor(document);
    const int start = clampPosition(document, qMin(selectionStart, selectionEnd));
    const int end = clampPosition(document, qMax(selectionStart, selectionEnd));
    if (start != end) {
        cursor.setPosition(start);
        cursor.setPosition(end, QTextCursor::KeepAnchor);
    } else {
        cursor.setPosition(clampPosition(document, cursorPosition));
    }
    return cursor;
}

QTextCursor makeInlineTarget(QTextDocument *document,
                             int selectionStart,
                             int selectionEnd,
                             int cursorPosition)
{
    QTextCursor cursor = makeSelection(document, selectionStart, selectionEnd, cursorPosition);
    if (cursor.hasSelection())
        return cursor;

    QTextCursor word = cursor;
    word.select(QTextCursor::WordUnderCursor);
    if (word.hasSelection())
        return word;

    const int position = clampPosition(document, cursorPosition);
    if (position > 0) {
        QTextCursor previous(document);
        previous.setPosition(position - 1);
        previous.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        if (previous.hasSelection())
            return previous;
    }
    return cursor;
}

QTextCharFormat formatAt(QTextDocument *document, int position)
{
    QTextCursor cursor(document);
    const int clamped = clampPosition(document, position);
    cursor.setPosition(clamped);
    if (!cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor)) {
        if (clamped > 0) {
            cursor.setPosition(clamped - 1);
            cursor.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        }
    }
    return cursor.charFormat();
}

double pointSizeForBlock(const QTextBlock &block)
{
    const double blockSize = block.charFormat().fontPointSize();
    if (blockSize > 0.0)
        return blockSize;

    for (QTextBlock::iterator it = block.begin(); it != block.end(); ++it) {
        const QTextFragment fragment = it.fragment();
        if (!fragment.isValid())
            continue;
        const double size = fragment.charFormat().fontPointSize();
        if (size > 0.0)
            return size;
        if (!fragment.text().trimmed().isEmpty())
            break;
    }
    return kBodyPointSize;
}

int headingLevelForSize(double pointSize)
{
    if (pointSize >= kHeading1Threshold)
        return 1;
    if (pointSize >= kHeading2Threshold)
        return 2;
    if (pointSize >= kHeading3Threshold)
        return 3;
    return 0;
}

QVector<BlockInfo> collectBlocks(QTextDocument *document,
                                 int selectionStart,
                                 int selectionEnd,
                                 int cursorPosition)
{
    QVector<BlockInfo> result;
    const bool hasSelection = selectionStart != selectionEnd;
    const int startPosition = hasSelection ? qMin(selectionStart, selectionEnd) : cursorPosition;
    int endPosition = hasSelection ? qMax(selectionStart, selectionEnd) : cursorPosition;

    QTextBlock first = document->findBlock(clampPosition(document, startPosition));
    QTextBlock last = document->findBlock(clampPosition(document, endPosition));
    if (!first.isValid())
        return result;

    // A selection ending exactly at the start of the next block should not
    // format that next block.
    if (hasSelection && last.isValid() && last != first && last.position() == endPosition)
        last = last.previous();

    if (!last.isValid() || last.blockNumber() < first.blockNumber())
        last = first;

    for (int number = first.blockNumber(); number <= last.blockNumber(); ++number) {
        const QTextBlock block = document->findBlockByNumber(number);
        if (!block.isValid())
            break;
        BlockInfo info;
        info.number = number;
        info.position = block.position();
        info.length = block.length();
        info.pointSize = pointSizeForBlock(block);
        result.append(info);
    }
    return result;
}

void setBlockCharacterFormat(const BlockInfo &info,
                             QTextDocument *document,
                             double pointSize,
                             bool forceWeight,
                             QFont::Weight weight)
{
    QTextBlock block = document->findBlockByNumber(info.number);
    if (!block.isValid())
        return;

    QTextCursor cursor(document);
    cursor.setPosition(block.position());
    QTextCharFormat format = block.charFormat();
    format.setFontFamilies({ QStringLiteral("Vazirmatn") });
    format.setFontPointSize(pointSize);
    if (forceWeight)
        format.setFontWeight(weight);
    cursor.setBlockCharFormat(format);
}

void applyHeading(QTextDocument *document,
                  const QVector<BlockInfo> &blocks,
                  int level)
{
    const double size = level == 0 ? kBodyPointSize
                       : level == 1 ? kHeading1PointSize
                       : level == 2 ? kHeading2PointSize
                                    : kHeading3PointSize;

    for (const BlockInfo &info : blocks) {
        QTextBlock block = document->findBlockByNumber(info.number);
        if (!block.isValid())
            continue;

        const bool wasHeading = headingLevelForSize(info.pointSize) > 0;
        const bool changeWeight = level > 0 || wasHeading;
        const QFont::Weight weight = level > 0 ? QFont::Bold : QFont::Normal;

        QTextCharFormat characterFormat;
        characterFormat.setFontFamilies({ QStringLiteral("Vazirmatn") });
        characterFormat.setFontPointSize(size);
        if (changeWeight)
            characterFormat.setFontWeight(weight);

        const int contentLength = qMax(0, info.length - 1);
        if (contentLength > 0) {
            QTextCursor content(document);
            content.setPosition(info.position);
            content.setPosition(info.position + contentLength, QTextCursor::KeepAnchor);
            content.mergeCharFormat(characterFormat);
        }

        setBlockCharacterFormat(info, document, size, changeWeight, weight);
    }
}

int listTypeOfBlock(const QTextBlock &block)
{
    QTextList *list = block.textList();
    if (!list)
        return 0;
    const QTextListFormat::Style style = list->format().style();
    if (style == QTextListFormat::ListDisc || style == QTextListFormat::ListCircle
        || style == QTextListFormat::ListSquare)
        return 1;
    return 2;
}

void applyList(QTextDocument *document, const QVector<BlockInfo> &blocks, int type)
{
    if (blocks.isEmpty() || type <= 0)
        return;

    const int currentType = listTypeOfBlock(document->findBlockByNumber(blocks.first().number));
    if (currentType == type) {
        for (const BlockInfo &info : blocks) {
            QTextBlock block = document->findBlockByNumber(info.number);
            if (!block.isValid())
                continue;
            if (QTextList *list = block.textList())
                list->remove(block);

            QTextCursor cursor(document);
            cursor.setPosition(block.position());
            QTextBlockFormat blockFormat = block.blockFormat();
            blockFormat.setIndent(0);
            cursor.setBlockFormat(blockFormat);
        }
        return;
    }

    const BlockInfo &first = blocks.first();
    const BlockInfo &last = blocks.last();
    QTextCursor cursor(document);
    cursor.setPosition(first.position);
    const int end = last.position + qMax(0, last.length - 1);
    cursor.setPosition(end, QTextCursor::KeepAnchor);

    QTextListFormat listFormat;
    listFormat.setIndent(1);
    listFormat.setStyle(type == 2 ? QTextListFormat::ListDecimal : QTextListFormat::ListDisc);
    cursor.createList(listFormat);
}

void applyAlignment(QTextDocument *document,
                    const QVector<BlockInfo> &blocks,
                    int alignment)
{
    Qt::Alignment flag = Qt::AlignRight;
    switch (alignment) {
    case 1:
        flag = Qt::AlignHCenter;
        break;
    case 2:
        flag = Qt::AlignLeft | Qt::AlignAbsolute;
        break;
    case 3:
        flag = Qt::AlignJustify;
        break;
    case 0:
    default:
        flag = Qt::AlignRight;
        break;
    }

    for (const BlockInfo &info : blocks) {
        QTextBlock block = document->findBlockByNumber(info.number);
        if (!block.isValid())
            continue;
        QTextBlockFormat blockFormat = block.blockFormat();
        blockFormat.setAlignment(flag);
        QTextCursor cursor(document);
        cursor.setPosition(block.position());
        cursor.setBlockFormat(blockFormat);
    }
}

void mergeBlockCharacterProperty(QTextDocument *document,
                                 int cursorPosition,
                                 const QTextCharFormat &format,
                                 bool clearColors)
{
    QTextCursor cursor(document);
    cursor.setPosition(clampPosition(document, cursorPosition));
    QTextCharFormat blockFormat = cursor.blockCharFormat();
    for (const QTextFormat::Property property : { QTextFormat::FontWeight,
                                                  QTextFormat::FontItalic,
                                                  QTextFormat::FontUnderline,
                                                  QTextFormat::FontStrikeOut,
                                                  QTextFormat::FontFamily,
                                                  QTextFormat::FontPointSize,
                                                  QTextFormat::ForegroundBrush,
                                                  QTextFormat::BackgroundBrush }) {
        if (format.hasProperty(property))
            blockFormat.setProperty(property, format.property(property));
        else if (clearColors
                 && (property == QTextFormat::ForegroundBrush
                     || property == QTextFormat::BackgroundBrush))
            blockFormat.clearProperty(property);
    }
    cursor.setBlockCharFormat(blockFormat);
}

void applyInline(QTextDocument *document,
                 const QString &command,
                 const QVariant &value,
                 int selectionStart,
                 int selectionEnd,
                 int cursorPosition)
{
    QTextCursor target = makeInlineTarget(document, selectionStart, selectionEnd, cursorPosition);
    const QTextCharFormat current = formatAt(document, target.hasSelection() ? target.selectionStart()
                                                                          : cursorPosition);
    QTextCharFormat format;

    if (command == QStringLiteral("bold")) {
        const bool makeBold = current.fontWeight() < QFont::DemiBold;
        format.setFontWeight(makeBold ? QFont::Bold : QFont::Normal);
    } else if (command == QStringLiteral("italic")) {
        format.setFontItalic(!current.fontItalic());
    } else if (command == QStringLiteral("underline")) {
        format.setFontUnderline(!current.fontUnderline());
    } else if (command == QStringLiteral("strike")) {
        format.setFontStrikeOut(!current.fontStrikeOut());
    } else if (command == QStringLiteral("clearFormat")) {
        format.setFontFamilies({ QStringLiteral("Vazirmatn") });
        format.setFontPointSize(kBodyPointSize);
        format.setFontWeight(QFont::Normal);
        format.setFontItalic(false);
        format.setFontUnderline(false);
        format.setFontStrikeOut(false);
        format.clearForeground();
        format.clearBackground();
    } else if (command == QStringLiteral("textColor") || command == QStringLiteral("highlight")) {
        QColor color = value.value<QColor>();
        if (!color.isValid())
            color = QColor(value.toString());
        const bool reset = !color.isValid() || color.alpha() == 0;
        if (command == QStringLiteral("textColor")) {
            if (reset)
                format.clearForeground();
            else
                format.setForeground(color);
        } else {
            if (reset)
                format.clearBackground();
            else
                format.setBackground(color);
        }
    } else {
        return;
    }

    target.mergeCharFormat(format);

    if (!target.hasSelection()) {
        const bool clearColors = command == QStringLiteral("textColor")
            || command == QStringLiteral("highlight") || command == QStringLiteral("clearFormat");
        mergeBlockCharacterProperty(document, cursorPosition, format, clearColors);
    }
}

} // namespace

double RichTextFormatter::bodyPointSize()
{
    return kBodyPointSize;
}

double RichTextFormatter::headingPointSize(int level)
{
    switch (level) {
    case 1:
        return kHeading1PointSize;
    case 2:
        return kHeading2PointSize;
    case 3:
        return kHeading3PointSize;
    default:
        return kBodyPointSize;
    }
}

RichTextState RichTextFormatter::stateAt(QTextDocument *document,
                                         int selectionStart,
                                         int selectionEnd,
                                         int cursorPosition,
                                         bool rightToLeft)
{
    RichTextState state;
    if (!document)
        return state;

    const bool hasSelection = selectionStart != selectionEnd;
    const int probePosition = hasSelection ? qMin(selectionStart, selectionEnd) : cursorPosition;
    const QTextCharFormat characterFormat = formatAt(document, probePosition);

    state.bold = characterFormat.fontWeight() >= QFont::DemiBold;
    state.italic = characterFormat.fontItalic();
    state.underline = characterFormat.fontUnderline();
    state.strikeOut = characterFormat.fontStrikeOut();
    if (characterFormat.foreground().style() != Qt::NoBrush)
        state.textColor = characterFormat.foreground().color();
    if (characterFormat.background().style() != Qt::NoBrush)
        state.highlightColor = characterFormat.background().color();

    QTextBlock block = document->findBlock(clampPosition(document, probePosition));
    if (!block.isValid())
        block = document->lastBlock();

    state.headingLevel = headingLevelForSize(pointSizeForBlock(block));
    state.listType = listTypeOfBlock(block);

    // A block without an explicit alignment follows the document's base text
    // direction. Report that direction as the active toolbar alignment so a
    // fresh note in an LTR language shows "Align left" as checked.
    const Qt::Alignment alignment = block.blockFormat().alignment();
    if (alignment.testFlag(Qt::AlignHCenter))
        state.alignment = 1;
    else if (alignment.testFlag(Qt::AlignJustify))
        state.alignment = 3;
    else if (alignment.testFlag(Qt::AlignAbsolute) && alignment.testFlag(Qt::AlignLeft))
        state.alignment = 2;
    else if (alignment.testFlag(Qt::AlignLeft) && !rightToLeft)
        state.alignment = 2;
    else if (alignment.testFlag(Qt::AlignRight))
        state.alignment = 0;
    else
        state.alignment = rightToLeft ? 0 : 2;

    return state;
}

void RichTextFormatter::apply(QTextDocument *document,
                              const QString &command,
                              const QVariant &value,
                              int selectionStart,
                              int selectionEnd,
                              int cursorPosition)
{
    if (!document)
        return;

    if (command == QStringLiteral("bold") || command == QStringLiteral("italic")
        || command == QStringLiteral("underline") || command == QStringLiteral("strike")
        || command == QStringLiteral("textColor") || command == QStringLiteral("highlight")
        || command == QStringLiteral("clearFormat")) {
        applyInline(document, command, value, selectionStart, selectionEnd, cursorPosition);
        return;
    }

    const QVector<BlockInfo> blocks =
        collectBlocks(document, selectionStart, selectionEnd, cursorPosition);
    if (blocks.isEmpty())
        return;

    if (command == QStringLiteral("heading")) {
        const int level = qBound(0, value.toInt(), 3);
        applyHeading(document, blocks, level);
    } else if (command == QStringLiteral("list")) {
        const int type = qBound(0, value.toInt(), 2);
        applyList(document, blocks, type);
    } else if (command == QStringLiteral("align")) {
        const int alignment = qBound(0, value.toInt(), 3);
        applyAlignment(document, blocks, alignment);
    }
}
