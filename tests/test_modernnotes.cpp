#include "database/DatabaseManager.h"
#include "database/FolderRepository.h"
#include "database/NoteRepository.h"
#include "localization/LocalizationManager.h"
#include "models/Note.h"
#include "services/BackupService.h"
#include "services/ExportService.h"
#include "services/ImportService.h"
#include "services/RichTextFormatter.h"
#include "utils/PersianDate.h"
#include "utils/TextUtils.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QScopedPointer>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTimeZone>
#include <QTranslator>
#include <QtTest>

namespace {

struct TestDatabase
{
    QTemporaryDir directory;
    QScopedPointer<DatabaseManager> manager;

    bool open()
    {
        if (!directory.isValid())
            return false;
        manager.reset(new DatabaseManager);
        QString error;
        if (!manager->open(directory.filePath(QStringLiteral("notes.db")), &error)) {
            qWarning("Database open failed: %s", qPrintable(error));
            return false;
        }
        return true;
    }
};

QStringList noteTitles(NoteRepository &repository, const NoteQuery &query = NoteQuery())
{
    QString error;
    const QVector<Note> notes = repository.list(query, &error);
    if (!error.isEmpty())
        qWarning("List failed: %s", qPrintable(error));
    QStringList titles;
    for (const Note &note : notes)
        titles.append(note.title);
    return titles;
}

} // namespace

class ModernNotesTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void persianFormatting();
    void searchNormalization();
    void databaseMigrationsAndValidation();
    void noteCrudAndFilters();
    void folderRepository();
    void richTextFormatting();
    void exportFormats();
    void markdownImport();
    void backupAndRestore();
    void textEncodingRoundTrip();
    void localizationLanguagesAndTranslations();
    void localizationCalendarAndNumberFormatting();
    void localizationLanguageCalendarMatrix();
    void localizationRelativeTimePlurals();
};

void ModernNotesTests::initTestCase()
{
    // Keep the localization tests away from the real application settings.
    QCoreApplication::setOrganizationName(QStringLiteral("ModernNotesTest"));
    QCoreApplication::setApplicationName(QStringLiteral("ModernNotesTest"));
    QSettings().clear();
}

void ModernNotesTests::persianFormatting()
{
    QCOMPARE(PersianDate::toPersianDigits(QStringLiteral("0123456789")),
             QString::fromUtf8("۰۱۲۳۴۵۶۷۸۹"));

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QString shortLabel = PersianDate::shortDate(now);
    QVERIFY(!shortLabel.isEmpty());
    QVERIFY(shortLabel.contains(QString::fromUtf8("۱۴")));

    const QString fullLabel = PersianDate::fullDate(now);
    QVERIFY(fullLabel.contains(QString::fromUtf8("ساعت")));

    const QString relative = PersianDate::relativeLabel(now);
    QVERIFY(!relative.isEmpty());

    const QString size = PersianDate::humanFileSize(1536 * 1024);
    QVERIFY(size.contains(QString::fromUtf8("مگابایت")));
}

void ModernNotesTests::searchNormalization()
{
    const QString normalized = TextUtils::normalizePersian(
        QString::fromUtf8("سلام دنيای زيبا\u200c"));
    QVERIFY(normalized.contains(QString::fromUtf8("دنیای")));
    QVERIFY(!normalized.contains(QChar(0x200C)));

    QCOMPARE(TextUtils::escapeLikePattern(QStringLiteral("50%_off\\")),
             QStringLiteral("50\\%\\_off\\\\"));
}

void ModernNotesTests::databaseMigrationsAndValidation()
{
    TestDatabase database;
    QVERIFY(database.open());

    QCOMPARE(DatabaseManager::latestSchemaVersion(), 2);
    QVERIFY(database.manager->isOpen());
    QVERIFY(QFileInfo::exists(database.manager->databasePath()));

    QString error;
    const QVector<Note> notes = NoteRepository(database.manager.data()).list(NoteQuery(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QVERIFY(notes.isEmpty());

    QVERIFY(DatabaseManager::validateDatabaseFile(database.manager->databasePath(), &error));

    const QString invalidPath = database.directory.filePath(QStringLiteral("invalid.db"));
    {
        QFile invalid(invalidPath);
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        invalid.write("not a sqlite database");
    }
    QVERIFY(!DatabaseManager::validateDatabaseFile(invalidPath, &error));
    QVERIFY(!error.isEmpty());
}

void ModernNotesTests::noteCrudAndFilters()
{
    TestDatabase database;
    QVERIFY(database.open());

    NoteRepository repository(database.manager.data());
    QString error;

    const int first = repository.create(-1, &error);
    QVERIFY2(first > 0, qPrintable(error));
    QVERIFY(repository.updateContent(first,
                                     QString::fromUtf8("سلام دنيا"),
                                     QStringLiteral("<p>سلام <b>دنیا</b></p>"),
                                     QString::fromUtf8("سلام دنیا یادداشت اول"),
                                     &error));

    const int second = repository.insertImported(
        QString::fromUtf8("یادداشت دوم"),
        QStringLiteral("<p>متن دوم</p>"),
        QString::fromUtf8("متن دوم"),
        -1,
        &error);
    QVERIFY2(second > 0, qPrintable(error));

    NoteQuery query;
    QCOMPARE(noteTitles(repository, query).size(), 2);

    query.search = QString::fromUtf8("دنیا");
    const QStringList searchResult = noteTitles(repository, query);
    QCOMPARE(searchResult.size(), 1);
    QCOMPARE(searchResult.first(), QString::fromUtf8("سلام دنيا"));

    query.search = QString::fromUtf8("دوم");
    QCOMPARE(noteTitles(repository, query).size(), 1);

    query.search.clear();
    QVERIFY(repository.setFavorite(first, true, &error));
    NoteQuery favorites;
    favorites.filter = NoteQuery::Favorites;
    QCOMPARE(noteTitles(repository, favorites).size(), 1);

    Note note;
    QVERIFY(repository.get(first, &note, &error));
    QVERIFY(note.favorite);
    QVERIFY(note.contentHtml.contains(QStringLiteral("<b>")));

    QVERIFY(repository.setArchived(first, true, &error));
    NoteQuery archived;
    archived.filter = NoteQuery::Archived;
    QCOMPARE(noteTitles(repository, archived).size(), 1);

    QVERIFY(repository.setArchived(first, false, &error));
    QVERIFY(repository.setTrashed(first, true, &error));
    NoteQuery trash;
    trash.filter = NoteQuery::Trash;
    QCOMPARE(noteTitles(repository, trash).size(), 1);

    QVERIFY(repository.setTrashed(first, false, &error));
    QVERIFY(repository.setTrashed(first, true, &error));
    QVERIFY(repository.deletePermanently(first, &error));
    QCOMPARE(noteTitles(repository, trash).size(), 0);

    const NoteCounts counts = repository.counts(&error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(counts.all, 1);
    QCOMPARE(counts.trash, 0);

    QVERIFY(repository.setTrashed(second, true, &error));
    QCOMPARE(repository.emptyTrash(&error), 1);
    QCOMPARE(repository.counts(&error).all, 0);
}

void ModernNotesTests::folderRepository()
{
    TestDatabase database;
    QVERIFY(database.open());

    FolderRepository folders(database.manager.data());
    NoteRepository notes(database.manager.data());
    QString error;

    const QColor color(QStringLiteral("#4f8cff"));
    const int folderId = folders.create(QString::fromUtf8("کار"), color, &error);
    QVERIFY2(folderId > 0, qPrintable(error));

    const int duplicate = folders.create(QString::fromUtf8("کار"), color, &error);
    QCOMPARE(duplicate, -1);
    QVERIFY(!error.isEmpty());

    Folder folder;
    QVERIFY(folders.get(folderId, &folder, &error));
    QCOMPARE(folder.name, QString::fromUtf8("کار"));
    QCOMPARE(folder.color.name(), color.name());

    const int noteId = notes.create(folderId, &error);
    QVERIFY(noteId > 0);
    QCOMPARE(notes.folderCounts(&error).value(folderId), 1);

    QVector<Folder> list = folders.list(&error);
    QCOMPARE(list.size(), 1);
    QCOMPARE(list.first().noteCount, 1);

    QVERIFY(folders.rename(folderId, QString::fromUtf8("خانه"), &error));
    QVERIFY(folders.setColor(folderId, QColor(QStringLiteral("#2acc8a")), &error));
    QVERIFY(folders.get(folderId, &folder, &error));
    QCOMPARE(folder.name, QString::fromUtf8("خانه"));
    QCOMPARE(folder.color.name(), QStringLiteral("#2acc8a"));

    QVERIFY(folders.remove(folderId, &error));
    Note note;
    QVERIFY(notes.get(noteId, &note, &error));
    QCOMPARE(note.folderId, -1);
}

void ModernNotesTests::richTextFormatting()
{
    QTextDocument document;
    document.setPlainText(QString::fromUtf8("سلام دنیا"));
    const int length = document.toPlainText().size();
    QVERIFY(length > 0);

    RichTextFormatter::apply(&document, QStringLiteral("bold"), QVariant(),
                             0, length, 0);
    RichTextState state = RichTextFormatter::stateAt(&document, 0, length, 0);
    QVERIFY(state.bold);

    RichTextFormatter::apply(&document, QStringLiteral("italic"), QVariant(),
                             0, length, 0);
    state = RichTextFormatter::stateAt(&document, 0, length, 0);
    QVERIFY(state.italic);

    RichTextFormatter::apply(&document, QStringLiteral("underline"), QVariant(),
                             0, length, 0);
    QVERIFY(RichTextFormatter::stateAt(&document, 0, length, 0).underline);

    RichTextFormatter::apply(&document, QStringLiteral("strike"), QVariant(),
                             0, length, 0);
    QVERIFY(RichTextFormatter::stateAt(&document, 0, length, 0).strikeOut);

    RichTextFormatter::apply(&document, QStringLiteral("heading"), 2,
                             0, length, 0);
    QVERIFY(RichTextFormatter::stateAt(&document, 0, length, 0).headingLevel == 2);

    RichTextFormatter::apply(&document, QStringLiteral("align"), 1,
                             0, length, 0);
    QVERIFY(RichTextFormatter::stateAt(&document, 0, length, 0).alignment == 1);

    RichTextFormatter::apply(&document, QStringLiteral("list"), 1,
                             0, length, 0);
    const QTextBlock block = document.firstBlock();
    QVERIFY(block.isValid());
    QVERIFY(block.textList() != nullptr);
    QCOMPARE(RichTextFormatter::stateAt(&document, 0, length, 0).listType, 1);

    RichTextFormatter::apply(&document, QStringLiteral("list"), 1,
                             0, length, 0);
    QVERIFY(document.firstBlock().textList() == nullptr);

    RichTextFormatter::apply(&document, QStringLiteral("textColor"),
                             QColor(QStringLiteral("#f14d4c")), 0, length, 0);
    QCOMPARE(RichTextFormatter::stateAt(&document, 0, length, 0).textColor.name(),
             QStringLiteral("#f14d4c"));

    RichTextFormatter::apply(&document, QStringLiteral("highlight"),
                             QColor(QStringLiteral("#33ffa430")), 0, length, 0);
    QVERIFY(RichTextFormatter::stateAt(&document, 0, length, 0).highlightColor.alpha() > 0);

    RichTextFormatter::apply(&document, QStringLiteral("clearFormat"), QVariant(),
                             0, length, 0);
    state = RichTextFormatter::stateAt(&document, 0, length, 0);
    QVERIFY(!state.italic);
    QVERIFY(!state.underline);
    QVERIFY(!state.strikeOut);
}

void ModernNotesTests::exportFormats()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    Note note;
    note.id = 1;
    note.title = QString::fromUtf8("یادداشت آزمایشی");
    note.contentHtml = QString::fromUtf8("<h1>عنوان</h1><p>سلام <b>دنیا</b></p>");
    note.contentText = QString::fromUtf8("عنوان\nسلام دنیا");

    const QString txt = directory.filePath(QStringLiteral("note.txt"));
    const QString markdown = directory.filePath(QStringLiteral("note.md"));
    const QString pdf = directory.filePath(QStringLiteral("note.pdf"));

    QString error;
    QVERIFY2(ExportService::exportNote(note, txt, ExportService::Format::Txt, &error),
             qPrintable(error));
    QVERIFY2(ExportService::exportNote(note, markdown, ExportService::Format::Markdown, &error),
             qPrintable(error));
    QVERIFY2(ExportService::exportNote(note, pdf, ExportService::Format::Pdf, &error),
             qPrintable(error));

    for (const QString &path : { txt, markdown, pdf }) {
        QVERIFY2(QFileInfo::exists(path), qPrintable(path));
        QVERIFY(QFileInfo(path).size() > 0);
    }

    bool ok = false;
    const QString txtContent = TextUtils::readTextFile(txt, &error, &ok);
    QVERIFY(ok);
    QVERIFY(txtContent.contains(QString::fromUtf8("سلام")));

    const QString mdContent = TextUtils::readTextFile(markdown, &error, &ok);
    QVERIFY(ok);
    QVERIFY(mdContent.contains(QStringLiteral("# ")));
    QVERIFY(mdContent.contains(QString::fromUtf8("دنیا")));

    QCOMPARE(ExportService::suggestedFileName(QString::fromUtf8("نام/تست"),
                                              ExportService::Format::Markdown),
             QStringLiteral("نام-تست.md"));
}

void ModernNotesTests::markdownImport()
{
    TestDatabase database;
    QVERIFY(database.open());
    NoteRepository repository(database.manager.data());
    QString error;

    const QString path = database.directory.filePath(QStringLiteral("incoming.md"));
    const QString markdown = QString::fromUtf8("# عنوان تست\n\nمتن **پررنگ** و فارسی.\n");
    QVERIFY(TextUtils::writeTextFile(path, markdown, false, &error));

    const ImportService::Result result =
        ImportService::importFiles({ path }, -1, &repository);
    QCOMPARE(result.imported, 1);
    QVERIFY2(result.errors.isEmpty(), qPrintable(result.errors.join(QLatin1Char('\n'))));
    QVERIFY(result.firstNoteId > 0);

    Note note;
    QVERIFY(repository.get(result.firstNoteId, &note, &error));
    QCOMPARE(note.title, QString::fromUtf8("عنوان تست"));
    QVERIFY(note.contentText.contains(QString::fromUtf8("پررنگ")));

    const QString txtPath = database.directory.filePath(QStringLiteral("incoming.txt"));
    QVERIFY(TextUtils::writeTextFile(txtPath, QString::fromUtf8("خط اول\nخط دوم"), true, &error));
    const ImportService::Result plain = ImportService::importFiles({ txtPath }, -1, &repository);
    QCOMPARE(plain.imported, 1);

    Note plainNote;
    QVERIFY(repository.get(plain.firstNoteId, &plainNote, &error));
    QCOMPARE(plainNote.title, QString::fromUtf8("خط اول"));
    QVERIFY(plainNote.contentText.contains(QString::fromUtf8("خط دوم")));
}

void ModernNotesTests::backupAndRestore()
{
    TestDatabase database;
    QVERIFY(database.open());
    NoteRepository repository(database.manager.data());
    QString error;

    const int first = repository.insertImported(
        QString::fromUtf8("ماندگار"),
        QStringLiteral("<p>اول</p>"),
        QString::fromUtf8("اول"),
        -1,
        &error);
    QVERIFY(first > 0);

    const QString backupPath = database.directory.filePath(QStringLiteral("backup.db"));
    QVERIFY2(BackupService::backup(database.manager.data(), backupPath, &error),
             qPrintable(error));
    QVERIFY(QFileInfo::exists(backupPath));
    QVERIFY(DatabaseManager::validateDatabaseFile(backupPath, &error));

    const int second = repository.insertImported(
        QString::fromUtf8("موقت"),
        QStringLiteral("<p>دوم</p>"),
        QString::fromUtf8("دوم"),
        -1,
        &error);
    QVERIFY(second > 0);
    QCOMPARE(noteTitles(repository).size(), 2);

    QVERIFY2(BackupService::restore(database.manager.data(), backupPath, &error),
             qPrintable(error));
    QVERIFY(database.manager->isOpen());

    const QStringList titles = noteTitles(repository);
    QCOMPARE(titles.size(), 1);
    QCOMPARE(titles.first(), QString::fromUtf8("ماندگار"));

    Note restored;
    QVERIFY(repository.get(first, &restored, &error));
    QVERIFY(!repository.get(second, &restored, &error));
}

void ModernNotesTests::textEncodingRoundTrip()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QString error;

    const QString utf8Path = directory.filePath(QStringLiteral("utf8.txt"));
    const QString utf8Text = QString::fromUtf8("سلام دنیا\nخط دوم");
    QVERIFY(TextUtils::writeTextFile(utf8Path, utf8Text, false, &error));

    bool ok = false;
    QCOMPARE(TextUtils::readTextFile(utf8Path, &error, &ok), utf8Text);
    QVERIFY(ok);

    const QString bomPath = directory.filePath(QStringLiteral("bom.txt"));
    QVERIFY(TextUtils::writeTextFile(bomPath, utf8Text, true, &error));
    QCOMPARE(TextUtils::readTextFile(bomPath, &error, &ok), utf8Text);
    QVERIFY(ok);

    QFile raw(utf8Path);
    QVERIFY(raw.open(QIODevice::ReadOnly));
    const QByteArray bytes = raw.readAll();
    QVERIFY(bytes.contains(QString::fromUtf8("دنیا").toUtf8()));
}

void ModernNotesTests::localizationLanguagesAndTranslations()
{
    LocalizationManager localization;

    QCOMPARE(localization.languages().size(), 26);
    QCOMPARE(localization.languages().first().toMap().value(QStringLiteral("code")).toString(),
             QStringLiteral("en"));

    // English is the shipped default and the fallback.
    QCOMPARE(localization.language(), QStringLiteral("en"));
    QVERIFY(!localization.rtl());
    QCOMPARE(localization.translate(QStringLiteral("Settings")), QStringLiteral("Settings"));

    // Persian is the original UI language, so its catalog is complete.
    QCOMPARE(localization.coverageFor(QStringLiteral("fa")), 100.0);
    localization.setLanguage(QStringLiteral("fa"));
    QCOMPARE(localization.language(), QStringLiteral("fa"));
    QVERIFY(localization.rtl());
    QCOMPARE(localization.translate(QStringLiteral("Settings")),
             QString::fromUtf8("تنظیمات"));
    QCOMPARE(localization.translate(QStringLiteral("Save")),
             QString::fromUtf8("ذخیره"));

    // Layout direction follows the language, not the region or calendar.
    localization.setLanguage(QStringLiteral("de"));
    QVERIFY(!localization.rtl());
    QCOMPARE(localization.translate(QStringLiteral("Settings")),
             QString::fromUtf8("Einstellungen"));

    localization.setLanguage(QStringLiteral("ar"));
    QVERIFY(localization.rtl());

    localization.setLanguage(QStringLiteral("en"));
    QVERIFY(!localization.rtl());
    QCOMPARE(localization.translate(QStringLiteral("Settings")), QStringLiteral("Settings"));
}

void ModernNotesTests::localizationCalendarAndNumberFormatting()
{
    LocalizationManager localization;
    localization.setLanguage(QStringLiteral("en"));
    localization.setNumberingSystem(QStringLiteral("latn"));
    localization.setDecimalSeparator(QStringLiteral("."));
    localization.setThousandsSeparator(QStringLiteral(","));
    localization.setUseGrouping(true);

    QCOMPARE(localization.integer(1234567), QStringLiteral("1,234,567"));
    QCOMPARE(localization.number(1234.5, 2), QStringLiteral("1,234.50"));

    const QDateTime stamp = QDateTime::fromString(
        QStringLiteral("2024-03-20T12:34:56Z"), Qt::ISODate);
    QVERIFY(stamp.isValid());
    const qint64 storedMillis = stamp.toMSecsSinceEpoch();

    localization.setTimeZone(QStringLiteral("UTC"));
    localization.setCalendar(QStringLiteral("gregorian"));
    const QString gregorian = localization.formatLongDate(stamp);
    QVERIFY(gregorian.contains(QStringLiteral("2024")));

    // Custom time and date patterns must not fall back to the locale's
    // combined date/time format.
    localization.setUse24HourTime(true);
    localization.setShowSeconds(false);
    QCOMPARE(localization.formatTime(stamp), QStringLiteral("12:34"));
    const QString dateTime = localization.formatDateTime(stamp);
    QVERIFY(dateTime.contains(QStringLiteral("12:34")));
    QCOMPARE(dateTime.count(QStringLiteral("2024")), 1);

    // Switching the display calendar must only change formatting. The stored
    // UTC value, the language and the region stay untouched.
    localization.setCalendar(QStringLiteral("persian"));
    const QString persian = localization.formatLongDate(stamp);
    QVERIFY(!persian.isEmpty());
    QVERIFY(persian != gregorian);
    QVERIFY(persian.contains(QString::fromUtf8("۱۴۰۳"))
            || persian.contains(QStringLiteral("1403")));
    QCOMPARE(localization.calendar(), QStringLiteral("persian"));
    QCOMPARE(stamp.toMSecsSinceEpoch(), storedMillis);

    localization.setLanguage(QStringLiteral("fa"));
    localization.setNumberingSystem(QStringLiteral("arabext"));
    QVERIFY(localization.integer(42).contains(QString::fromUtf8("۴۲")));

    localization.setNumberingSystem(QStringLiteral("latn"));
    QCOMPARE(localization.integer(42), QStringLiteral("42"));
    QCOMPARE(localization.language(), QStringLiteral("fa"));
    QCOMPARE(stamp.toMSecsSinceEpoch(), storedMillis);
}

void ModernNotesTests::localizationLanguageCalendarMatrix()
{
    LocalizationManager localization;
    const QDateTime stamp = QDateTime::fromString(
        QStringLiteral("2024-03-20T12:34:56Z"), Qt::ISODate);
    QVERIFY(stamp.isValid());
    const qint64 storedMillis = stamp.toMSecsSinceEpoch();

    const QVariantList languages = localization.languages();
    const QVariantList calendars = localization.calendars();
    QCOMPARE(languages.size(), 26);
    QCOMPARE(calendars.size(), 9);

    for (const QVariant &languageValue : languages) {
        const QVariantMap languageMap = languageValue.toMap();
        const QString code = languageMap.value(QStringLiteral("code")).toString();
        const bool expectedRtl = languageMap.value(QStringLiteral("rtl")).toBool();

        localization.setLanguage(code);
        QCOMPARE(localization.language(), code);
        QCOMPARE(localization.rtl(), expectedRtl);

        // Every shipped non-English catalog is complete; English is the source.
        if (code != QStringLiteral("en"))
            QCOMPARE(localization.coverageFor(code), 100.0);

        for (const QVariant &calendarValue : calendars) {
            const QString id = calendarValue.toMap()
                                   .value(QStringLiteral("id")).toString();
            localization.setCalendar(id);
            QCOMPARE(localization.calendar(), id);

            QVERIFY(!localization.formatShortDate(stamp).isEmpty());
            QVERIFY(!localization.formatLongDate(stamp).isEmpty());
            QVERIFY(!localization.formatTime(stamp).isEmpty());
            QVERIFY(!localization.monthName(1).isEmpty());
            QVERIFY(!localization.weekdayName(1).isEmpty());

            // Display settings never rewrite the stored UTC instant or language.
            QCOMPARE(stamp.toMSecsSinceEpoch(), storedMillis);
            QCOMPARE(localization.language(), code);
        }
    }

    localization.setCalendar(QStringLiteral("gregorian"));
    localization.setLanguage(QStringLiteral("en"));
}

void ModernNotesTests::localizationRelativeTimePlurals()
{
    LocalizationManager localization;
    localization.setNumberingSystem(QStringLiteral("latn"));
    const QDateTime now = QDateTime::currentDateTimeUtc();

    // Arabic distinguishes one, two, few and other. The one/two forms are
    // written without a numeral and must not trigger QString::arg warnings.
    localization.setLanguage(QStringLiteral("ar"));
    QCOMPARE(localization.relativeLabel(now.addSecs(-60)),
             QString::fromUtf8("قبل دقيقة واحدة"));
    QCOMPARE(localization.relativeLabel(now.addSecs(-2 * 60)),
             QString::fromUtf8("قبل دقيقتين"));
    QVERIFY(localization.relativeLabel(now.addSecs(-5 * 60))
                .contains(QStringLiteral("5")));

    // Russian selects one/few/many from the value.
    localization.setLanguage(QStringLiteral("ru"));
    QVERIFY(localization.relativeLabel(now.addSecs(-60))
                .contains(QString::fromUtf8("минуту")));
    QVERIFY(localization.relativeLabel(now.addSecs(-3 * 60))
                .contains(QString::fromUtf8("минуты")));
    QVERIFY(localization.relativeLabel(now.addSecs(-5 * 60))
                .contains(QString::fromUtf8("минут")));

    // Polish: 1 / 3 / 5 use three different forms.
    localization.setLanguage(QStringLiteral("pl"));
    QVERIFY(localization.relativeLabel(now.addSecs(-60))
                .contains(QString::fromUtf8("minutę")));
    QVERIFY(localization.relativeLabel(now.addSecs(-3 * 60))
                .contains(QString::fromUtf8("minuty")));
    QVERIFY(localization.relativeLabel(now.addSecs(-5 * 60))
                .contains(QString::fromUtf8("minut")));

    // Every language produces a non-empty label with no unresolved placeholder.
    for (const QVariant &value : localization.languages()) {
        const QString code = value.toMap().value(QStringLiteral("code")).toString();
        localization.setLanguage(code);
        const QString label = localization.relativeLabel(now.addSecs(-5 * 60));
        QVERIFY2(!label.isEmpty(), qPrintable(code));
        QVERIFY2(!label.contains(QStringLiteral("%1")), qPrintable(code));
    }

    localization.setLanguage(QStringLiteral("en"));
}

QTEST_MAIN(ModernNotesTests)

#include "test_modernnotes.moc"
