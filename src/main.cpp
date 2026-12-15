#include "controllers/ApplicationController.h"
#include "database/DatabaseManager.h"
#include "database/FolderRepository.h"
#include "database/NoteRepository.h"
#include "localization/LocalizationManager.h"
#include "services/SettingsService.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

namespace {

QStringList loadBundledFonts()
{
    const QStringList files = {
        QStringLiteral(":/resources/fonts/Vazirmatn-Regular.ttf"),
        QStringLiteral(":/resources/fonts/Vazirmatn-Medium.ttf"),
        QStringLiteral(":/resources/fonts/Vazirmatn-SemiBold.ttf"),
        QStringLiteral(":/resources/fonts/Vazirmatn-Bold.ttf")
    };

    QStringList families;
    for (const QString &file : files) {
        const int id = QFontDatabase::addApplicationFont(file);
        if (id >= 0) {
            const QStringList loaded = QFontDatabase::applicationFontFamilies(id);
            for (const QString &family : loaded) {
                if (!families.contains(family))
                    families.append(family);
            }
        }
    }
    return families;
}

// Vazirmatn covers Latin, Arabic and Persian but not CJK, Indic or Thai
// scripts. Qt's automatic font fallback is unreliable for those collections on
// some Windows builds, so register the relevant system fonts explicitly when
// they are present and expose their families as fallbacks. No font data is
// redistributed: only fonts already installed on the machine are used.
QStringList loadScriptFallbackFonts()
{
    QStringList candidates;
#ifdef Q_OS_WIN
    QString fontDir = qEnvironmentVariable("WINDIR");
    if (fontDir.isEmpty())
        fontDir = QStringLiteral("C:/Windows");
    fontDir += QStringLiteral("/Fonts");
    candidates = {
        fontDir + QStringLiteral("/msyh.ttc"),      // Microsoft YaHei (zh-CN)
        fontDir + QStringLiteral("/msjh.ttc"),      // Microsoft JhengHei (zh-TW)
        fontDir + QStringLiteral("/YuGothR.ttc"),   // Yu Gothic (ja)
        fontDir + QStringLiteral("/malgun.ttf"),    // Malgun Gothic (ko)
        fontDir + QStringLiteral("/Nirmala.ttc"),   // Devanagari, Bengali, ...
        fontDir + QStringLiteral("/LeelawUI.ttf")   // Thai
    };
#elif defined(Q_OS_MACOS)
    candidates = {
        QStringLiteral("/System/Library/Fonts/PingFang.ttc"),
        QStringLiteral("/System/Library/Fonts/Hiragino Sans GB.ttc"),
        QStringLiteral("/System/Library/Fonts/ヒラギノ角ゴシック W3.ttc"),
        QStringLiteral("/System/Library/Fonts/AppleSDGothicNeo.ttc"),
        QStringLiteral("/System/Library/Fonts/Supplemental/Devanagari Sangam MN.ttc"),
        QStringLiteral("/System/Library/Fonts/Supplemental/Bangla Sangam MN.ttc"),
        QStringLiteral("/System/Library/Fonts/Supplemental/Thonburi.ttc")
    };
#else
    candidates = {
        QStringLiteral("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"),
        QStringLiteral("/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc"),
        QStringLiteral("/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc"),
        QStringLiteral("/usr/share/fonts/opentype/noto/NotoSansCJKsc-Regular.otf"),
        QStringLiteral("/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc"),
        QStringLiteral("/usr/share/fonts/wqy-zenhei/wqy-zenhei.ttc"),
        QStringLiteral("/usr/share/fonts/truetype/noto/NotoSansDevanagari-Regular.ttf"),
        QStringLiteral("/usr/share/fonts/truetype/noto/NotoSansBengali-Regular.ttf"),
        QStringLiteral("/usr/share/fonts/truetype/noto/NotoSansThai-Regular.ttf")
    };
#endif
    QStringList families;
    for (const QString &file : candidates) {
        if (!QFileInfo::exists(file))
            continue;
        const int id = QFontDatabase::addApplicationFont(file);
        if (id < 0)
            continue;
        for (const QString &family : QFontDatabase::applicationFontFamilies(id)) {
            if (!families.contains(family))
                families.append(family);
        }
    }
    return families;
}

bool copyDirectoryContents(const QString &sourcePath, const QString &targetPath)
{
    const QDir source(sourcePath);
    if (!source.exists())
        return true;

    QDir target(targetPath);
    if (!target.exists() && !QDir().mkpath(targetPath))
        return false;

    const QFileInfoList entries = source.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo &entry : entries) {
        const QString destination = target.filePath(entry.fileName());
        if (entry.isDir()) {
            if (!copyDirectoryContents(entry.absoluteFilePath(), destination))
                return false;
        } else if (!QFileInfo::exists(destination)) {
            if (!QFile::copy(entry.absoluteFilePath(), destination))
                return false;
        }
    }
    return true;
}

// TeleNote 1.0.0 used a different application identity.  Import that profile
// once, before any QSettings object or database path is created, so existing
// notes and preferences survive the rename.  A ModernNotes profile always wins.
void migrateLegacyProfile()
{
    const QString newDataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (newDataDirectory.isEmpty())
        return;

    const QString organization = QGuiApplication::organizationName();
    const QString application = QGuiApplication::applicationName();
    QGuiApplication::setOrganizationName(QStringLiteral("TeleNote"));
    QGuiApplication::setApplicationName(QStringLiteral("TeleNote"));
    const QString legacyDataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QGuiApplication::setOrganizationName(organization);
    QGuiApplication::setApplicationName(application);

    if (legacyDataDirectory.isEmpty() || legacyDataDirectory == newDataDirectory)
        return;

    if (!QFileInfo::exists(newDataDirectory) && QDir(legacyDataDirectory).exists()) {
        if (copyDirectoryContents(legacyDataDirectory, newDataDirectory))
            qInfo("Imported the previous TeleNote profile from %s",
                  qPrintable(legacyDataDirectory));
    }

    QSettings current;
    if (!current.allKeys().isEmpty())
        return;

    QSettings legacy(QSettings::NativeFormat, QSettings::UserScope,
                     QStringLiteral("TeleNote"), QStringLiteral("TeleNote"));
    const QStringList keys = legacy.allKeys();
    if (keys.isEmpty())
        return;
    for (const QString &key : keys)
        current.setValue(key, legacy.value(key));
    current.sync();
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("ModernNotes"));
    QGuiApplication::setApplicationName(QStringLiteral("ModernNotes"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("ModernNotes"));
    QGuiApplication::setApplicationVersion(QStringLiteral("1.0.0"));
#ifdef Q_OS_LINUX
    QGuiApplication::setDesktopFileName(QStringLiteral("modernnotes"));
#endif

    QIcon windowIcon;
    for (const int size : { 16, 24, 32, 48, 64, 128, 256, 512 }) {
        windowIcon.addFile(
            QStringLiteral(":/resources/icons/modernnotes-%1.png").arg(size));
    }
    QGuiApplication::setWindowIcon(windowIcon);
    migrateLegacyProfile();

    // Language, region, calendar and formatting are independent; the manager
    // defaults to English on a fresh profile and restores the user's choice
    // afterwards.
    LocalizationManager localization;

    // The Basic style is fully stylable and ships with Qt, so the Graphite
    // design tokens control every visible surface.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QStringList fontFamilies = loadBundledFonts();
    fontFamilies.append(loadScriptFallbackFonts());
    QFont defaultFont;
    defaultFont.setFamilies(fontFamilies);
    defaultFont.setPointSizeF(10.5);
    QGuiApplication::setFont(defaultFont);

    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/Theme.qml")),
                             "ModernNotes", 1, 0, "Theme");
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/Format.qml")),
                             "ModernNotes", 1, 0, "Format");

    DatabaseManager database;
    QString databaseError;
    QString databasePath = qEnvironmentVariable("MN_DATABASE_PATH");
    if (databasePath.isEmpty())
        databasePath = DatabaseManager::defaultDatabasePath();
    if (!database.open(databasePath, &databaseError)) {
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("fatalError"), databaseError);
        engine.rootContext()->setContextProperty(QStringLiteral("localization"), &localization);
        engine.load(QUrl(QStringLiteral("qrc:/qml/Fatal.qml")));
        if (engine.rootObjects().isEmpty())
            return 1;
        return app.exec();
    }

    NoteRepository noteRepository(&database);
    FolderRepository folderRepository(&database);
    SettingsService settings;
    ApplicationController controller(&database, &noteRepository, &folderRepository,
                                     &settings, &localization);

    QQmlApplicationEngine engine;
    QObject::connect(&localization, &LocalizationManager::retranslate,
                     &engine, &QQmlEngine::retranslate);

    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("localization"), &localization);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return 1;

    // Deployment smoke test hook: build scripts set MN_SMOKE_TEST to prove that
    // the QML tree was instantiated, the root window is visible and the SQLite
    // database opened. Normal launches never set this variable.
    if (qEnvironmentVariableIsSet("MN_SMOKE_TEST")) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        const bool ready = window && window->isVisible();
        qInfo("MN_SMOKE_TEST ready=%d", ready ? 1 : 0);
        QTimer::singleShot(1500, &app, [&app, ready]() { app.exit(ready ? 0 : 3); });
    }

    return app.exec();
}
