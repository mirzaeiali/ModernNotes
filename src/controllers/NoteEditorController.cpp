#include "controllers/NoteEditorController.h"

#include "database/NoteRepository.h"
#include "localization/LocalizationManager.h"
#include "services/SettingsService.h"
#include "utils/PersianDate.h"

#include <QCoreApplication>
#include <QFont>
#include <QQuickTextDocument>
#include <QRegularExpression>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextOption>

NoteEditorController::NoteEditorController(NoteRepository *repository,
                                           SettingsService *settings,
                                           LocalizationManager *localization,
                                           QObject *parent)
    : QObject(parent)
    , m_repository(repository)
    , m_settings(settings)
    , m_localization(localization)
{
    m_saveStatusLabel = statusLabel(m_saveStatus);

    if (m_localization) {
        connect(m_localization, &LocalizationManager::retranslate, this, [this]() {
            m_saveStatusLabel = statusLabel(m_saveStatus);
            updateModifiedLabel();
            emit saveStatusChanged();
            emit metadataChanged();
        });
        connect(m_localization, &LocalizationManager::languageChanged,
                this, [this]() {
                    configureDocument();
                    emit formatChanged();
                });
    }

    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(850);
    m_maxSaveTimer.setSingleShot(true);
    m_maxSaveTimer.setInterval(5000);
    m_savePulseTimer.setSingleShot(true);
    m_savePulseTimer.setInterval(90);

    connect(&m_debounceTimer, &QTimer::timeout, this, &NoteEditorController::requestSave);
    connect(&m_maxSaveTimer, &QTimer::timeout, this, &NoteEditorController::requestSave);
    connect(&m_savePulseTimer, &QTimer::timeout, this, &NoteEditorController::commitSave);
}

int NoteEditorController::noteId() const
{
    return m_noteId;
}

bool NoteEditorController::hasNote() const
{
    return m_noteId >= 0;
}

QString NoteEditorController::title() const
{
    return m_title;
}

QString NoteEditorController::saveStatus() const
{
    return m_saveStatus;
}

QString NoteEditorController::saveStatusLabel() const
{
    return m_saveStatusLabel;
}

QString NoteEditorController::modifiedLabel() const
{
    return m_modifiedLabel;
}

bool NoteEditorController::readOnly() const
{
    return m_readOnly;
}

bool NoteEditorController::dirty() const
{
    return m_dirty;
}

int NoteEditorController::wordCount() const
{
    return m_wordCount;
}

int NoteEditorController::characterCount() const
{
    return m_characterCount;
}

bool NoteEditorController::favorite() const
{
    return m_favorite;
}

bool NoteEditorController::archived() const
{
    return m_archived;
}

bool NoteEditorController::trashed() const
{
    return m_trashed;
}

int NoteEditorController::folderId() const
{
    return m_folderId;
}

QString NoteEditorController::folderName() const
{
    return m_folderName;
}

QColor NoteEditorController::folderColor() const
{
    return m_folderColor;
}

bool NoteEditorController::canUndo() const
{
    return m_document && m_document->isUndoAvailable();
}

bool NoteEditorController::canRedo() const
{
    return m_document && m_document->isRedoAvailable();
}

bool NoteEditorController::bold() const
{
    return m_formatState.bold;
}

bool NoteEditorController::italic() const
{
    return m_formatState.italic;
}

bool NoteEditorController::underline() const
{
    return m_formatState.underline;
}

bool NoteEditorController::strikeOut() const
{
    return m_formatState.strikeOut;
}

int NoteEditorController::headingLevel() const
{
    return m_formatState.headingLevel;
}

int NoteEditorController::listType() const
{
    return m_formatState.listType;
}

int NoteEditorController::alignment() const
{
    return m_formatState.alignment;
}

QColor NoteEditorController::textColor() const
{
    return m_formatState.textColor;
}

QColor NoteEditorController::highlightColor() const
{
    return m_formatState.highlightColor;
}

QTextDocument *NoteEditorController::document() const
{
    if (m_document)
        return m_document.data();
    if (m_quickDocument)
        return m_quickDocument->textDocument();
    return nullptr;
}

void NoteEditorController::attachDocument(QObject *textDocumentObject)
{
    auto *quickDocument = qobject_cast<QQuickTextDocument *>(textDocumentObject);
    if (quickDocument == m_quickDocument) {
        if (m_hasPendingContent && m_noteId >= 0)
            applyPendingContent();
        return;
    }

    if (m_document)
        disconnect(m_document, nullptr, this, nullptr);

    m_quickDocument = quickDocument;
    m_document = quickDocument ? quickDocument->textDocument() : nullptr;

    if (m_document) {
        connect(m_document, &QTextDocument::contentsChanged,
                this, &NoteEditorController::onDocumentContentsChanged);
        connect(m_document, &QTextDocument::undoAvailable, this, [this](bool) {
            emit undoStateChanged();
        });
        connect(m_document, &QTextDocument::redoAvailable, this, [this](bool) {
            emit undoStateChanged();
        });
        configureDocument();
        if (m_hasPendingContent && m_noteId >= 0)
            applyPendingContent();
    }

    emit undoStateChanged();
}

void NoteEditorController::configureDocument()
{
    QTextDocument *doc = document();
    if (!doc)
        return;

    QFont font(QStringLiteral("Vazirmatn"));
    font.setPointSizeF(12.5);
    doc->setDefaultFont(font);

    QTextOption option = doc->defaultTextOption();
    option.setTextDirection(m_localization && m_localization->rtl()
                                ? Qt::RightToLeft
                                : Qt::LeftToRight);
    doc->setDefaultTextOption(option);

    doc->setDocumentMargin(0);
    doc->setUseDesignMetrics(true);
}

void NoteEditorController::clearDocument()
{
    QTextDocument *doc = document();
    if (!doc)
        return;

    m_loading = true;
    doc->clear();

    QTextCursor cursor(doc);
    QTextCharFormat characterFormat;
    characterFormat.setFontFamilies({ QStringLiteral("Vazirmatn") });
    characterFormat.setFontPointSize(12.5);
    cursor.setBlockCharFormat(characterFormat);

    doc->setModified(false);
    doc->clearUndoRedoStacks();
    m_loading = false;
}

void NoteEditorController::applyPendingContent()
{
    QTextDocument *doc = document();
    if (!doc)
        return;

    m_loading = true;

    if (m_pendingHtml.trimmed().isEmpty() && m_pendingText.trimmed().isEmpty()) {
        doc->clear();
        QTextCursor cursor(doc);
        QTextCharFormat characterFormat;
        characterFormat.setFontFamilies({ QStringLiteral("Vazirmatn") });
        characterFormat.setFontPointSize(12.5);
        cursor.setBlockCharFormat(characterFormat);
    } else if (m_pendingHtml.trimmed().isEmpty()) {
        doc->setPlainText(m_pendingText);
    } else {
        doc->setHtml(m_pendingHtml);
    }

    configureDocument();
    doc->setModified(false);
    doc->clearUndoRedoStacks();

    m_plainText = doc->toPlainText();
    updateCounts();
    m_hasPendingContent = false;
    m_dirty = false;
    m_loading = false;

    setSaveStatus(QStringLiteral("saved"));
    emit dirtyChanged();
    updateFormatState(0, 0, 0);
    emit undoStateChanged();
    emit countsChanged();
}

bool NoteEditorController::openNote(const Note &note)
{
    if (m_dirty && !saveNow())
        return false;

    m_debounceTimer.stop();
    m_maxSaveTimer.stop();
    m_savePulseTimer.stop();

    m_noteId = note.id;
    m_title = note.title;
    m_pendingHtml = note.contentHtml;
    m_pendingText = note.contentText;
    m_hasPendingContent = true;
    m_readOnly = note.trashed;
    m_favorite = note.favorite;
    m_archived = note.archived;
    m_trashed = note.trashed;
    m_folderId = note.folderId;
    m_folderName = note.folderName;
    m_folderColor = note.folderColor.isValid() ? note.folderColor : QColor(Qt::transparent);
    m_modifiedAt = note.modifiedAt;
    m_formatState = RichTextState();
    updateModifiedLabel();

    emit noteChanged();
    emit titleChanged();
    emit metadataChanged();
    emit formatChanged();

    if (m_document)
        applyPendingContent();

    if (!m_document) {
        m_dirty = false;
        setSaveStatus(QStringLiteral("saved"));
    }

    return true;
}

void NoteEditorController::closeNote()
{
    if (m_dirty)
        saveNow();

    m_debounceTimer.stop();
    m_maxSaveTimer.stop();
    m_savePulseTimer.stop();

    const int previousId = m_noteId;
    m_noteId = -1;
    m_title.clear();
    m_pendingHtml.clear();
    m_pendingText.clear();
    m_hasPendingContent = false;
    m_plainText.clear();
    m_readOnly = false;
    m_dirty = false;
    m_favorite = false;
    m_archived = false;
    m_trashed = false;
    m_folderId = -1;
    m_folderName.clear();
    m_folderColor = QColor(Qt::transparent);
    m_modifiedAt = QDateTime();
    m_wordCount = 0;
    m_characterCount = 0;
    m_formatState = RichTextState();
    updateModifiedLabel();
    setSaveStatus(QStringLiteral("saved"));

    if (m_document)
        clearDocument();

    if (previousId >= 0)
        emit dirtyChanged();
    emit countsChanged();
    emit noteChanged();
    emit titleChanged();
    emit metadataChanged();
    emit formatChanged();
    emit undoStateChanged();
}

void NoteEditorController::updateMetadataFromNote(const Note &note)
{
    if (note.id != m_noteId)
        return;

    m_favorite = note.favorite;
    m_archived = note.archived;
    m_trashed = note.trashed;
    m_folderId = note.folderId;
    m_folderName = note.folderName;
    m_folderColor = note.folderColor.isValid() ? note.folderColor : QColor(Qt::transparent);
    if (note.modifiedAt.isValid())
        m_modifiedAt = note.modifiedAt;
    setReadOnlyInternal(note.trashed);
    updateModifiedLabel();
    emit metadataChanged();
}

void NoteEditorController::setReadOnlyInternal(bool readOnly)
{
    m_readOnly = readOnly;
}

void NoteEditorController::setTitle(const QString &title)
{
    if (m_readOnly || m_loading || m_noteId < 0)
        return;

    QString cleaned = title;
    cleaned.replace(QLatin1Char('\n'), QLatin1Char(' '));
    cleaned.replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (cleaned == m_title)
        return;

    m_title = cleaned;
    emit titleChanged();
    markDirty();
}

void NoteEditorController::updateFormatState(int selectionStart,
                                             int selectionEnd,
                                             int cursorPosition)
{
    QTextDocument *doc = document();
    if (!doc)
        return;
    m_formatState = RichTextFormatter::stateAt(
        doc, selectionStart, selectionEnd, cursorPosition,
        !m_localization || m_localization->rtl());
    emit formatChanged();
}

void NoteEditorController::applyCommand(const QString &command,
                                        int selectionStart,
                                        int selectionEnd,
                                        int cursorPosition,
                                        const QVariant &value)
{
    if (m_readOnly)
        return;

    QTextDocument *doc = document();
    if (!doc)
        return;

    RichTextFormatter::apply(doc, command, value, selectionStart, selectionEnd, cursorPosition);
    updateFormatState(selectionStart, selectionEnd, cursorPosition);
}

void NoteEditorController::undo()
{
    if (QTextDocument *doc = document())
        doc->undo();
}

void NoteEditorController::redo()
{
    if (QTextDocument *doc = document())
        doc->redo();
}

void NoteEditorController::onDocumentContentsChanged()
{
    if (m_loading || m_readOnly || m_noteId < 0)
        return;

    QTextDocument *doc = document();
    if (!doc)
        return;

    m_plainText = doc->toPlainText();
    updateCounts();
    markDirty();
}

void NoteEditorController::updateCounts()
{
    int words = 0;
    if (!m_plainText.trimmed().isEmpty()) {
        static const QRegularExpression whitespace(QStringLiteral("\\s+"));
        words = m_plainText.split(whitespace, Qt::SkipEmptyParts).size();
    }

    const int characters = m_plainText.size();
    if (words == m_wordCount && characters == m_characterCount)
        return;

    m_wordCount = words;
    m_characterCount = characters;
    emit countsChanged();
}

void NoteEditorController::markDirty()
{
    if (m_readOnly || m_noteId < 0 || m_loading)
        return;

    if (!m_dirty) {
        m_dirty = true;
        emit dirtyChanged();
    }

    if (m_saveStatus != QStringLiteral("saving"))
        setSaveStatus(QStringLiteral("dirty"));

    if (m_settings && m_settings->autosaveEnabled()) {
        m_debounceTimer.start();
        if (!m_maxSaveTimer.isActive())
            m_maxSaveTimer.start();
    }
}

QString NoteEditorController::statusLabel(const QString &status) const
{
    if (status == QStringLiteral("saving"))
        return QCoreApplication::translate("", "Saving…");
    if (status == QStringLiteral("dirty"))
        return QCoreApplication::translate("", "Unsaved");
    if (status == QStringLiteral("error"))
        return QCoreApplication::translate("", "Save error");
    return QCoreApplication::translate("", "Saved");
}

void NoteEditorController::setSaveStatus(const QString &status)
{
    const QString label = statusLabel(status);
    if (m_saveStatus == status && m_saveStatusLabel == label)
        return;
    m_saveStatus = status;
    m_saveStatusLabel = label;
    emit saveStatusChanged();
}

void NoteEditorController::requestSave()
{
    if (!m_dirty || m_noteId < 0)
        return;

    m_debounceTimer.stop();
    m_maxSaveTimer.stop();
    if (m_saveStatus != QStringLiteral("saving"))
        setSaveStatus(QStringLiteral("saving"));

    if (!m_savePulseTimer.isActive())
        m_savePulseTimer.start();
}

void NoteEditorController::commitSave()
{
    if (!m_dirty) {
        setSaveStatus(QStringLiteral("saved"));
        return;
    }
    performSave();
}

bool NoteEditorController::performSave()
{
    QTextDocument *doc = document();
    if (!doc || m_noteId < 0)
        return true;

    if (!m_dirty) {
        setSaveStatus(QStringLiteral("saved"));
        return true;
    }

    const QString html = doc->toHtml();
    const QString plainText = doc->toPlainText();

    QString error;
    if (!m_repository
        || !m_repository->updateContent(m_noteId, m_title.trimmed(), html, plainText, &error)) {
        setSaveStatus(QStringLiteral("error"));
        m_debounceTimer.stop();
        m_maxSaveTimer.stop();
        emit saveFailed(error.isEmpty()
                            ? QCoreApplication::translate("", "Could not save the note.")
                            : error);
        return false;
    }

    m_debounceTimer.stop();
    m_maxSaveTimer.stop();
    m_savePulseTimer.stop();

    m_plainText = plainText;
    updateCounts();
    m_dirty = false;
    m_modifiedAt = QDateTime::currentDateTimeUtc();
    updateModifiedLabel();
    doc->setModified(false);
    setSaveStatus(QStringLiteral("saved"));
    emit dirtyChanged();
    emit metadataChanged();
    emit noteSaved(m_noteId);
    return true;
}

bool NoteEditorController::saveNow()
{
    m_debounceTimer.stop();
    m_maxSaveTimer.stop();
    m_savePulseTimer.stop();
    if (m_noteId < 0)
        return true;
    if (!m_dirty) {
        setSaveStatus(QStringLiteral("saved"));
        return true;
    }
    return performSave();
}

void NoteEditorController::updateModifiedLabel()
{
    if (!m_modifiedAt.isValid()) {
        m_modifiedLabel.clear();
        return;
    }
    m_modifiedLabel = m_localization ? m_localization->formatDateTime(m_modifiedAt)
                                     : PersianDate::fullDate(m_modifiedAt);
}
