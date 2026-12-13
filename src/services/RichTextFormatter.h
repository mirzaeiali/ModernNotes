#pragma once

#include <QColor>
#include <QString>
#include <QVariant>

class QTextDocument;

struct RichTextState
{
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strikeOut = false;
    int headingLevel = 0; // 0 = body, 1..3 = headings
    int listType = 0;     // 0 = none, 1 = bullet, 2 = numbered
    int alignment = 0;    // 0 = right, 1 = center, 2 = left, 3 = justify
    QColor textColor = QColor(Qt::transparent);
    QColor highlightColor = QColor(Qt::transparent);
};

/**
 * All QTextDocument rich-text mutation lives here, away from the editor
 * controller and completely away from QML.
 */
class RichTextFormatter
{
public:
    static RichTextState stateAt(QTextDocument *document,
                                 int selectionStart,
                                 int selectionEnd,
                                 int cursorPosition,
                                 bool rightToLeft = true);

    static void apply(QTextDocument *document,
                      const QString &command,
                      const QVariant &value,
                      int selectionStart,
                      int selectionEnd,
                      int cursorPosition);

    static double bodyPointSize();
    static double headingPointSize(int level);
};
