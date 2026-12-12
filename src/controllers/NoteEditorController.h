#pragma once

#include <QColor>
#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include "models/Note.h"
#include "services/RichTextFormatter.h"

class LocalizationManager;
class NoteRepository;
class SettingsService;
class QQuickTextDocument;
class QTextDocument;

/**
 * Owns the rich-text editing session: document attachment, debounced autosave,
 * formatting commands and save state reporting.
 */
class NoteEditorController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int noteId READ noteId NOTIFY noteChanged)
    Q_PROPERTY(bool hasNote READ hasNote NOTIFY noteChanged)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QString saveStatus READ saveStatus NOTIFY saveStatusChanged)
    Q_PROPERTY(QString saveStatusLabel READ saveStatusLabel NOTIFY saveStatusChanged)
    Q_PROPERTY(QString modifiedLabel READ modifiedLabel NOTIFY metadataChanged)
    Q_PROPERTY(bool readOnly READ readOnly NOTIFY metadataChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(int wordCount READ wordCount NOTIFY countsChanged)
    Q_PROPERTY(int characterCount READ characterCount NOTIFY countsChanged)

    Q_PROPERTY(bool favorite READ favorite NOTIFY metadataChanged)
    Q_PROPERTY(bool archived READ archived NOTIFY metadataChanged)
    Q_PROPERTY(bool trashed READ trashed NOTIFY metadataChanged)
    Q_PROPERTY(int folderId READ folderId NOTIFY metadataChanged)
    Q_PROPERTY(QString folderName READ folderName NOTIFY metadataChanged)
    Q_PROPERTY(QColor folderColor READ folderColor NOTIFY metadataChanged)

    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStateChanged)

    Q_PROPERTY(bool bold READ bold NOTIFY formatChanged)
    Q_PROPERTY(bool italic READ italic NOTIFY formatChanged)
    Q_PROPERTY(bool underline READ underline NOTIFY formatChanged)
    Q_PROPERTY(bool strikeOut READ strikeOut NOTIFY formatChanged)
    Q_PROPERTY(int headingLevel READ headingLevel NOTIFY formatChanged)
    Q_PROPERTY(int listType READ listType NOTIFY formatChanged)
    Q_PROPERTY(int alignment READ alignment NOTIFY formatChanged)
    Q_PROPERTY(QColor textColor READ textColor NOTIFY formatChanged)
    Q_PROPERTY(QColor highlightColor READ highlightColor NOTIFY formatChanged)

public:
    NoteEditorController(NoteRepository *repository,
                         SettingsService *settings,
                         LocalizationManager *localization = nullptr,
                         QObject *parent = nullptr);

    int noteId() const;
    bool hasNote() const;
    QString title() const;
    QString saveStatus() const;
    QString saveStatusLabel() const;
    QString modifiedLabel() const;
    bool readOnly() const;
    bool dirty() const;
    int wordCount() const;
    int characterCount() const;

    bool favorite() const;
    bool archived() const;
    bool trashed() const;
    int folderId() const;
    QString folderName() const;
    QColor folderColor() const;

    bool canUndo() const;
    bool canRedo() const;

    bool bold() const;
    bool italic() const;
    bool underline() const;
    bool strikeOut() const;
    int headingLevel() const;
    int listType() const;
    int alignment() const;
    QColor textColor() const;
    QColor highlightColor() const;

    /** Load a note into the editor. Saves the previous note first. */
    bool openNote(const Note &note);
    void closeNote();
    void updateMetadataFromNote(const Note &note);

    /** Writes pending changes immediately. Returns false on database failure. */
    Q_INVOKABLE bool saveNow();

    Q_INVOKABLE void attachDocument(QObject *textDocumentObject);
    Q_INVOKABLE void setTitle(const QString &title);
    Q_INVOKABLE void updateFormatState(int selectionStart, int selectionEnd, int cursorPosition);
    Q_INVOKABLE void applyCommand(const QString &command,
                                  int selectionStart,
                                  int selectionEnd,
                                  int cursorPosition,
                                  const QVariant &value = QVariant());
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

signals:
    void noteChanged();
    void titleChanged();
    void saveStatusChanged();
    void dirtyChanged();
    void countsChanged();
    void metadataChanged();
    void formatChanged();
    void undoStateChanged();
    void noteSaved(int noteId);
    void saveFailed(const QString &message);

private slots:
    void onDocumentContentsChanged();
    void requestSave();
    void commitSave();

private:
    QTextDocument *document() const;
    void configureDocument();
    void applyPendingContent();
    void clearDocument();
    void updateCounts();
    void markDirty();
    void setSaveStatus(const QString &status);
    bool performSave();
    void updateModifiedLabel();
    void setReadOnlyInternal(bool readOnly);
    QString statusLabel(const QString &status) const;

    NoteRepository *m_repository = nullptr;
    SettingsService *m_settings = nullptr;
    LocalizationManager *m_localization = nullptr;

    QPointer<QQuickTextDocument> m_quickDocument;
    QPointer<QTextDocument> m_document;

    int m_noteId = -1;
    QString m_title;
    QString m_pendingHtml;
    QString m_pendingText;
    QString m_plainText;
    QString m_modifiedLabel;
    QString m_saveStatus = QStringLiteral("saved");
    QString m_saveStatusLabel;

    bool m_readOnly = false;
    bool m_dirty = false;
    bool m_loading = false;
    bool m_hasPendingContent = false;

    bool m_favorite = false;
    bool m_archived = false;
    bool m_trashed = false;
    int m_folderId = -1;
    QString m_folderName;
    QColor m_folderColor = Qt::transparent;
    QDateTime m_modifiedAt;

    int m_wordCount = 0;
    int m_characterCount = 0;

    RichTextState m_formatState;

    QTimer m_debounceTimer;
    QTimer m_maxSaveTimer;
    QTimer m_savePulseTimer;
};
