#include "controllers/ApplicationController.h"
#include "database/DatabaseManager.h"
#include "database/FolderRepository.h"
#include "database/NoteRepository.h"
#include "localization/LocalizationManager.h"
#include "services/SettingsService.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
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

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("TeleNote"));
    QGuiApplication::setOrganizationDomain(QStringLiteral("telenote.local"));
    QGuiApplication::setApplicationName(QStringLiteral("TeleNote"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("TeleNote"));
    QGuiApplication::setApplicationVersion(QStringLiteral("1.0.0"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/resources/icons/telenote.svg")));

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
                             "TeleNote", 1, 0, "Theme");
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/Format.qml")),
                             "TeleNote", 1, 0, "Format");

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

    if (qEnvironmentVariableIsSet("MN_QML_DIAG")) {
        const QDir directory(QStringLiteral(":/qml/components"));
        const QStringList files = directory.entryList({ QStringLiteral("*.qml") }, QDir::Files);
        for (const QString &file : files) {
            QQmlComponent component(&engine,
                                    QUrl(QStringLiteral("qrc:/qml/components/") + file));
            if (component.isError()) {
                for (const QQmlError &error : component.errors())
                    qWarning().noquote() << "DIAG" << error.toString();
            }
        }
    }

    engine.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("localization"), &localization);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
