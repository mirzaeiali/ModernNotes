#include "localization/LocalizationManager.h"

#include "localization/CalendarFormatter.h"

#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSettings>
#include <QTimeZone>
#include <QTranslator>

#include <algorithm>

namespace {

struct LanguageEntry
{
    const char *code;
    const char *nativeName;
    bool rtl;
};

const LanguageEntry kLanguages[] = {
    { "en", "English", false },
    { "fa", "فارسی", true },
    { "ar", "العربية", true },
    { "de", "Deutsch", false },
    { "fr", "Français", false },
    { "es", "Español", false },
    { "zh-CN", "简体中文", false },
    { "zh-TW", "繁體中文", false },
    { "ja", "日本語", false },
    { "ko", "한국어", false },
    { "hi", "हिन्दी", false },
    { "ur", "اردو", true },
    { "tr", "Türkçe", false },
    { "ru", "Русский", false },
    { "pt", "Português", false },
    { "it", "Italiano", false },
    { "nl", "Nederlands", false },
    { "id", "Bahasa Indonesia", false },
    { "vi", "Tiếng Việt", false },
    { "th", "ไทย", false },
    { "pl", "Polski", false },
    { "uk", "Українська", false },
    { "sv", "Svenska", false },
    { "el", "Ελληνικά", false },
    { "he", "עברית", true },
    { "bn", "বাংলা", false }
};

QString translatedText(const QString &english)
{
    const QByteArray id = english.toUtf8();
    return QCoreApplication::translate("", id.constData());
}

QString languageCode(const QString &code)
{
    QString normalized = code.trimmed();
    if (normalized == QStringLiteral("zh_CN"))
        return QStringLiteral("zh-CN");
    if (normalized == QStringLiteral("zh_TW"))
        return QStringLiteral("zh-TW");
    return normalized;
}

bool knownLanguage(const QString &code)
{
    for (const LanguageEntry &entry : kLanguages) {
        if (languageCode(QString::fromUtf8(entry.code)) == code)
            return true;
    }
    return false;
}

} // namespace

LocalizationManager::LocalizationManager(QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings)
{
    m_language = languageCode(m_settings->value(QStringLiteral("localization/language"),
                                                QStringLiteral("en")).toString());
    if (!knownLanguage(m_language))
        m_language = QStringLiteral("en");

    m_region = m_settings->value(QStringLiteral("localization/region"), QString()).toString();
    m_calendar = m_settings->value(QStringLiteral("localization/calendar"),
                                   QStringLiteral("gregorian")).toString();
    m_numberingSystem = m_settings->value(QStringLiteral("localization/numberingSystem"),
                                          QString()).toString();
    m_decimalSeparator = m_settings->value(QStringLiteral("localization/decimalSeparator"),
                                           QString()).toString();
    m_thousandsSeparator = m_settings->value(QStringLiteral("localization/thousandsSeparator"),
                                             QString()).toString();
    m_currencyCode = m_settings->value(QStringLiteral("localization/currency"), QString()).toString();
    m_useGrouping = m_settings->value(QStringLiteral("localization/useGrouping"), true).toBool();
    m_shortDateStyle = m_settings->value(QStringLiteral("localization/shortDateStyle"),
                                         QStringLiteral("locale")).toString();
    m_longDateStyle = m_settings->value(QStringLiteral("localization/longDateStyle"),
                                        QStringLiteral("locale")).toString();
    m_use24HourTime = m_settings->value(
        QStringLiteral("localization/use24HourTime"),
        !QLocale::system().timeFormat().contains(QLatin1Char('a'))).toBool();
    m_showSeconds = m_settings->value(QStringLiteral("localization/showSeconds"), false).toBool();
    m_timeZone = m_settings->value(QStringLiteral("localization/timeZone"), QString()).toString();
    m_firstDayOfWeek = m_settings->value(QStringLiteral("localization/firstDayOfWeek"), -1).toInt();
    m_weekNumbering = m_settings->value(QStringLiteral("localization/weekNumbering"),
                                        QStringLiteral("region")).toString();

    loadCoverage();
    applyTranslator();
    applyApplicationDirection();

    const auto touch = [this]() {
        ++m_revision;
        emit revisionChanged();
    };
    connect(this, &LocalizationManager::languageChanged, this, touch);
    connect(this, &LocalizationManager::regionChanged, this, touch);
    connect(this, &LocalizationManager::calendarChanged, this, touch);
    connect(this, &LocalizationManager::numberFormatChanged, this, touch);
    connect(this, &LocalizationManager::dateTimeChanged, this, touch);
    connect(this, &LocalizationManager::timeZoneChanged, this, touch);
    connect(this, &LocalizationManager::weekChanged, this, touch);
}

LocalizationManager::~LocalizationManager()
{
    if (m_translator) {
        QCoreApplication::removeTranslator(m_translator);
        delete m_translator;
        m_translator = nullptr;
    }
    delete m_settings;
    m_settings = nullptr;
}

QString LocalizationManager::storedString(const QString &key, const QString &fallback) const
{
    return m_settings->value(key, fallback).toString();
}

void LocalizationManager::storeString(const QString &key, const QString &value)
{
    m_settings->setValue(key, value);
    m_settings->sync();
}

QString LocalizationManager::language() const
{
    return m_language;
}

void LocalizationManager::setLanguage(const QString &code)
{
    const QString normalized = languageCode(code);
    if (normalized == m_language || !knownLanguage(normalized))
        return;

    m_language = normalized;
    storeString(QStringLiteral("localization/language"), m_language);
    applyTranslator();
    applyApplicationDirection();
    emit languageChanged();
    emit retranslate();
}

QString LocalizationManager::languageName() const
{
    return languageNativeName(m_language);
}

bool LocalizationManager::rtl() const
{
    return isRtlLanguage(m_language);
}

QString LocalizationManager::defaultRegion() const
{
    const QString code = QLocale::territoryToCode(QLocale::system().territory());
    return code.isEmpty() ? QStringLiteral("US") : code;
}

QString LocalizationManager::region() const
{
    return m_region.isEmpty() ? defaultRegion() : m_region;
}

void LocalizationManager::setRegion(const QString &code)
{
    const QString normalized = code.trimmed().toUpper();
    if (normalized == m_region)
        return;
    m_region = normalized;
    storeString(QStringLiteral("localization/region"), m_region);
    emit regionChanged();
    emit numberFormatChanged();
    emit weekChanged();
    emit retranslate();
}

QString LocalizationManager::regionName() const
{
    const QLocale::Territory territory = QLocale::codeToTerritory(region());
    if (territory == QLocale::AnyTerritory)
        return region();
    const QLocale uiLocale(m_language);
    QString name = CalendarFormatter::territoryName(region(), localeName());
    if (name.isEmpty())
        name = uiLocale.territoryToString(territory);
    if (name.isEmpty() || name == region())
        name = QLocale(QLocale::English).territoryToString(territory);
    return name.isEmpty() ? region() : QStringLiteral("%1 (%2)").arg(name, region());
}

QString LocalizationManager::calendar() const
{
    return m_calendar.isEmpty() ? QStringLiteral("gregorian") : m_calendar;
}

void LocalizationManager::setCalendar(const QString &id)
{
    const QString normalized = id.trimmed().toLower();
    if (normalized == calendar())
        return;
    m_calendar = normalized;
    storeString(QStringLiteral("localization/calendar"), m_calendar);
    emit calendarChanged();
    emit retranslate();
}

QString LocalizationManager::calendarName() const
{
    for (const QVariant &value : calendars()) {
        const QVariantMap entry = value.toMap();
        if (entry.value(QStringLiteral("id")).toString() == calendar())
            return entry.value(QStringLiteral("label")).toString();
    }
    return calendar();
}

QString LocalizationManager::effectiveNumberingSystem() const
{
    if (!m_numberingSystem.isEmpty() && m_numberingSystem != QStringLiteral("auto"))
        return m_numberingSystem;

    const QString code = region();
    if (code == QStringLiteral("IR") || code == QStringLiteral("AF"))
        return QStringLiteral("arabext");
    static const QStringList arabicCountries = {
        QStringLiteral("EG"), QStringLiteral("SA"), QStringLiteral("AE"),
        QStringLiteral("IQ"), QStringLiteral("JO"), QStringLiteral("KW"),
        QStringLiteral("QA"), QStringLiteral("BH"), QStringLiteral("OM"),
        QStringLiteral("YE"), QStringLiteral("SY"), QStringLiteral("LY"),
        QStringLiteral("DZ"), QStringLiteral("MA"), QStringLiteral("TN"),
        QStringLiteral("SD"), QStringLiteral("PS"), QStringLiteral("LB")
    };
    if (arabicCountries.contains(code))
        return QStringLiteral("arab");
    return QStringLiteral("latn");
}

QString LocalizationManager::numberingSystem() const
{
    return effectiveNumberingSystem();
}

void LocalizationManager::setNumberingSystem(const QString &id)
{
    const QString normalized = id.trimmed();
    if (normalized == m_numberingSystem)
        return;
    m_numberingSystem = (normalized == QStringLiteral("auto")) ? QString() : normalized;
    storeString(QStringLiteral("localization/numberingSystem"), m_numberingSystem);
    emit numberFormatChanged();
    emit retranslate();
}

QString LocalizationManager::localeDecimalSeparator() const
{
    const QLocale locale = QLocale(localeName());
    const QString value = locale.decimalPoint();
    return value.isEmpty() ? QStringLiteral(".") : value;
}

QString LocalizationManager::localeThousandsSeparator() const
{
    const QLocale locale = QLocale(localeName());
    const QString value = locale.groupSeparator();
    return value.isEmpty() ? QStringLiteral(",") : value;
}

QString LocalizationManager::decimalSeparator() const
{
    return m_decimalSeparator.isEmpty() ? localeDecimalSeparator() : m_decimalSeparator;
}

void LocalizationManager::setDecimalSeparator(const QString &separator)
{
    if (separator == m_decimalSeparator)
        return;
    m_decimalSeparator = separator;
    storeString(QStringLiteral("localization/decimalSeparator"), separator);
    emit numberFormatChanged();
    emit retranslate();
}

QString LocalizationManager::thousandsSeparator() const
{
    return m_thousandsSeparator.isEmpty() ? localeThousandsSeparator() : m_thousandsSeparator;
}

void LocalizationManager::setThousandsSeparator(const QString &separator)
{
    if (separator == m_thousandsSeparator)
        return;
    m_thousandsSeparator = separator;
    storeString(QStringLiteral("localization/thousandsSeparator"), separator);
    emit numberFormatChanged();
    emit retranslate();
}

bool LocalizationManager::useGrouping() const
{
    return m_useGrouping;
}

void LocalizationManager::setUseGrouping(bool enabled)
{
    if (enabled == m_useGrouping)
        return;
    m_useGrouping = enabled;
    m_settings->setValue(QStringLiteral("localization/useGrouping"), enabled);
    m_settings->sync();
    emit numberFormatChanged();
    emit retranslate();
}

QString LocalizationManager::defaultCurrencyCode() const
{
    QLocale locale(QLocale::English, QLocale::codeToTerritory(region()));
    const QString code = locale.currencySymbol(QLocale::CurrencyIsoCode);
    return code.isEmpty() ? QStringLiteral("USD") : code;
}

QString LocalizationManager::currencyCode() const
{
    return m_currencyCode.isEmpty() ? defaultCurrencyCode() : m_currencyCode;
}

void LocalizationManager::setCurrencyCode(const QString &code)
{
    const QString normalized = code.trimmed().toUpper();
    if (normalized == m_currencyCode)
        return;
    m_currencyCode = normalized;
    storeString(QStringLiteral("localization/currency"), m_currencyCode);
    emit numberFormatChanged();
    emit retranslate();
}

QString LocalizationManager::currencySymbol() const
{
    // An explicit currency code is authoritative; the symbol derived from the
    // region would be misleading (for example EUR displayed with a dollar sign).
    if (!m_currencyCode.isEmpty())
        return m_currencyCode;

    QLocale locale(QLocale::English, QLocale::codeToTerritory(region()));
    QString symbol = locale.currencySymbol(QLocale::CurrencySymbol);
    if (symbol.isEmpty() || symbol == currencyCode())
        symbol = currencyCode();
    return symbol;
}

QString LocalizationManager::shortDateStyle() const
{
    return m_shortDateStyle.isEmpty() ? QStringLiteral("locale") : m_shortDateStyle;
}

void LocalizationManager::setShortDateStyle(const QString &style)
{
    if (style == m_shortDateStyle)
        return;
    m_shortDateStyle = style;
    storeString(QStringLiteral("localization/shortDateStyle"), m_shortDateStyle);
    emit dateTimeChanged();
    emit retranslate();
}

QString LocalizationManager::longDateStyle() const
{
    return m_longDateStyle.isEmpty() ? QStringLiteral("locale") : m_longDateStyle;
}

void LocalizationManager::setLongDateStyle(const QString &style)
{
    if (style == m_longDateStyle)
        return;
    m_longDateStyle = style;
    storeString(QStringLiteral("localization/longDateStyle"), m_longDateStyle);
    emit dateTimeChanged();
    emit retranslate();
}

bool LocalizationManager::use24HourTime() const
{
    return m_use24HourTime;
}

void LocalizationManager::setUse24HourTime(bool enabled)
{
    if (enabled == m_use24HourTime)
        return;
    m_use24HourTime = enabled;
    m_settings->setValue(QStringLiteral("localization/use24HourTime"), enabled);
    m_settings->sync();
    emit dateTimeChanged();
    emit retranslate();
}

bool LocalizationManager::showSeconds() const
{
    return m_showSeconds;
}

void LocalizationManager::setShowSeconds(bool enabled)
{
    if (enabled == m_showSeconds)
        return;
    m_showSeconds = enabled;
    m_settings->setValue(QStringLiteral("localization/showSeconds"), enabled);
    m_settings->sync();
    emit dateTimeChanged();
    emit retranslate();
}

QString LocalizationManager::timeZone() const
{
    if (!m_timeZone.isEmpty() && QTimeZone(m_timeZone.toUtf8()).isValid())
        return m_timeZone;
    return QString::fromUtf8(QTimeZone::systemTimeZoneId());
}

void LocalizationManager::setTimeZone(const QString &id)
{
    const QString normalized = id.trimmed();
    if (normalized == m_timeZone)
        return;
    if (!normalized.isEmpty() && !QTimeZone(normalized.toUtf8()).isValid())
        return;
    m_timeZone = normalized;
    storeString(QStringLiteral("localization/timeZone"), m_timeZone);
    emit timeZoneChanged();
    emit dateTimeChanged();
    emit retranslate();
}

QString LocalizationManager::timeZoneLabel() const
{
    return QStringLiteral("%1 (%2)").arg(
        timeZone(), CalendarFormatter::timeZoneOffsetLabel(timeZone()));
}

int LocalizationManager::firstDayOfWeek() const
{
    if (m_firstDayOfWeek >= 1 && m_firstDayOfWeek <= 7)
        return m_firstDayOfWeek;
    return CalendarFormatter::firstDayOfWeek(timeZone(), localeName());
}

void LocalizationManager::setFirstDayOfWeek(int day)
{
    const int bounded = (day >= 1 && day <= 7) ? day : -1;
    if (bounded == m_firstDayOfWeek)
        return;
    m_firstDayOfWeek = bounded;
    m_settings->setValue(QStringLiteral("localization/firstDayOfWeek"), m_firstDayOfWeek);
    m_settings->sync();
    emit weekChanged();
    emit retranslate();
}

QString LocalizationManager::firstDayName() const
{
    const int day = firstDayOfWeek();
    if (day >= 1 && day <= 7) {
        const QStringList names = weekdayNames();
        if (names.size() == 7)
            return names.at(day - 1);
    }
    return QString();
}

QString LocalizationManager::weekNumbering() const
{
    return m_weekNumbering.isEmpty() ? QStringLiteral("region") : m_weekNumbering;
}

void LocalizationManager::setWeekNumbering(const QString &value)
{
    if (value == m_weekNumbering)
        return;
    m_weekNumbering = value;
    storeString(QStringLiteral("localization/weekNumbering"), m_weekNumbering);
    emit weekChanged();
    emit retranslate();
}

QVariantList LocalizationManager::languages() const
{
    QVariantList result;
    for (const LanguageEntry &entry : kLanguages) {
        const QString code = QString::fromUtf8(entry.code);
        QVariantMap map;
        map.insert(QStringLiteral("code"), code);
        map.insert(QStringLiteral("nativeName"), QString::fromUtf8(entry.nativeName));
        map.insert(QStringLiteral("label"), QString::fromUtf8(entry.nativeName));
        map.insert(QStringLiteral("rtl"), entry.rtl);
        map.insert(QStringLiteral("coverage"), coverageFor(code));
        result.append(map);
    }
    return result;
}

QVariantList LocalizationManager::regions() const
{
    QVariantList result;
    result.append(QVariantMap{
        { QStringLiteral("code"), QString() },
        { QStringLiteral("name"), translatedText(QStringLiteral("System default")) },
        { QStringLiteral("label"), translatedText(QStringLiteral("System default")) }
    });

    QVector<QPair<QString, QString>> entries;
    entries.reserve(250);
    const QLocale uiLocale(m_language);
    for (int value = 1; value <= static_cast<int>(QLocale::LastTerritory); ++value) {
        const auto territory = static_cast<QLocale::Territory>(value);
        const QString code = QLocale::territoryToCode(territory);
        if (code.isEmpty())
            continue;
        QString name = CalendarFormatter::territoryName(code, localeName());
        if (name.isEmpty())
            name = uiLocale.territoryToString(territory);
        if (name.isEmpty() || name == code)
            name = QLocale(QLocale::English).territoryToString(territory);
        if (name.isEmpty())
            name = code;
        entries.append({ code, QStringLiteral("%1 (%2)").arg(name, code) });
    }
    std::sort(entries.begin(), entries.end(), [](const auto &left, const auto &right) {
        return left.second < right.second;
    });
    for (const auto &entry : entries) {
        result.append(QVariantMap{
            { QStringLiteral("code"), entry.first },
            { QStringLiteral("name"), entry.second },
            { QStringLiteral("label"), entry.second }
        });
    }
    return result;
}

QVariantList LocalizationManager::calendars() const
{
    struct Entry { const char *id; const char *label; };
    static const Entry entries[] = {
        { "gregorian", "Gregorian" },
        { "persian", "Solar Hijri" },
        { "islamic", "Islamic" },
        { "islamic-civil", "Islamic Civil" },
        { "hebrew", "Hebrew" },
        { "chinese", "Chinese" },
        { "japanese", "Japanese" },
        { "buddhist", "Buddhist" },
        { "indian", "Indian National" }
    };
    QVariantList result;
    for (const Entry &entry : entries) {
        result.append(QVariantMap{
            { QStringLiteral("id"), QString::fromUtf8(entry.id) },
            { QStringLiteral("label"), translatedText(QString::fromUtf8(entry.label)) }
        });
    }
    return result;
}

QVariantList LocalizationManager::numberingSystems() const
{
    struct Entry { const char *id; const char *label; };
    static const Entry entries[] = {
        { "auto", "Default (region)" },
        { "latn", "Western digits" },
        { "arab", "Arabic-Indic digits" },
        { "arabext", "Persian digits" }
    };
    QVariantList result;
    for (const Entry &entry : entries) {
        result.append(QVariantMap{
            { QStringLiteral("id"), QString::fromUtf8(entry.id) },
            { QStringLiteral("label"), translatedText(QString::fromUtf8(entry.label)) }
        });
    }
    return result;
}

QVariantList LocalizationManager::dateStyles() const
{
    struct Entry { const char *id; const char *label; };
    static const Entry entries[] = {
        { "locale", "Regional format" },
        { "dmy", "Day / Month / Year" },
        { "mdy", "Month / Day / Year" },
        { "ymd", "Year / Month / Day" },
        { "dmyLong", "Full day and month" },
        { "mdyLong", "Full month and day" },
        { "ymdLong", "Full year and month" }
    };
    QVariantList result;
    for (const Entry &entry : entries) {
        result.append(QVariantMap{
            { QStringLiteral("id"), QString::fromUtf8(entry.id) },
            { QStringLiteral("label"), translatedText(QString::fromUtf8(entry.label)) }
        });
    }
    return result;
}

QVariantList LocalizationManager::weekNumberingOptions() const
{
    struct Entry { const char *id; const char *label; };
    static const Entry entries[] = {
        { "region", "Regional" },
        { "iso", "ISO 8601" },
        { "simple", "Simple" }
    };
    QVariantList result;
    for (const Entry &entry : entries) {
        result.append(QVariantMap{
            { QStringLiteral("id"), QString::fromUtf8(entry.id) },
            { QStringLiteral("label"), translatedText(QString::fromUtf8(entry.label)) }
        });
    }
    return result;
}

QVariantList LocalizationManager::timeZones() const
{
    QVariantList result;
    result.append(QVariantMap{
        { QStringLiteral("id"), QString() },
        { QStringLiteral("label"), translatedText(QStringLiteral("System default")) }
    });

    QStringList ids;
    const QList<QByteArray> available = QTimeZone::availableTimeZoneIds();
    ids.reserve(available.size());
    for (const QByteArray &id : available)
        ids.append(QString::fromUtf8(id));
    ids.sort(Qt::CaseInsensitive);

    for (const QString &id : ids) {
        result.append(QVariantMap{
            { QStringLiteral("id"), id },
            { QStringLiteral("label"), QStringLiteral("%1  —  %2").arg(
                id, CalendarFormatter::timeZoneOffsetLabel(id)) }
        });
    }
    return result;
}

QString LocalizationManager::languageNativeName(const QString &code) const
{
    for (const LanguageEntry &entry : kLanguages) {
        if (languageCode(QString::fromUtf8(entry.code)) == languageCode(code))
            return QString::fromUtf8(entry.nativeName);
    }
    return code;
}

bool LocalizationManager::isRtlLanguage(const QString &code) const
{
    for (const LanguageEntry &entry : kLanguages) {
        if (languageCode(QString::fromUtf8(entry.code)) == languageCode(code))
            return entry.rtl;
    }
    return false;
}

double LocalizationManager::coverageFor(const QString &code) const
{
    if (code == QStringLiteral("en"))
        return 100.0;
    if (!m_coverage.contains(code))
        return 0.0;
    const QVariantMap entry = m_coverage.value(code).toMap();
    return entry.value(QStringLiteral("coverage")).toDouble();
}

QString LocalizationManager::coverageText(const QString &code) const
{
    return number(qRound(coverageFor(code)), 0) + QStringLiteral("%");
}

QString LocalizationManager::formatShortDate(const QDateTime &utc) const
{
    QString style = shortDateStyle();
    if (style == QStringLiteral("locale"))
        style = QStringLiteral("short");
    return applyDigits(CalendarFormatter::formatDate(
        utc, timeZone(), localeName(), calendar(), style));
}

QString LocalizationManager::formatLongDate(const QDateTime &utc) const
{
    QString style = longDateStyle();
    if (style == QStringLiteral("locale"))
        style = QStringLiteral("long");
    return applyDigits(CalendarFormatter::formatDate(
        utc, timeZone(), localeName(), calendar(), style));
}

QString LocalizationManager::formatTime(const QDateTime &utc) const
{
    return applyDigits(CalendarFormatter::formatTime(
        utc, timeZone(), localeName(), use24HourTime(), showSeconds()));
}

QString LocalizationManager::formatDateTime(const QDateTime &utc) const
{
    QString style = longDateStyle();
    if (style == QStringLiteral("locale"))
        style = QStringLiteral("long");
    return applyDigits(CalendarFormatter::formatDateTime(
        utc, timeZone(), localeName(), calendar(), style,
        use24HourTime(), showSeconds()));
}

QString LocalizationManager::relativeLabel(const QDateTime &utc) const
{
    if (!utc.isValid())
        return QString();

    const QTimeZone zone(timeZone().toUtf8());
    const QDateTime local = utc.toTimeZone(zone.isValid() ? zone : QTimeZone::systemTimeZone());
    const QDateTime now = QDateTime::currentDateTimeUtc().toTimeZone(
        zone.isValid() ? zone : QTimeZone::systemTimeZone());
    const qint64 seconds = local.secsTo(now);

    if (seconds >= 0 && seconds < 60)
        return localized("Just now");

    if (seconds >= 0 && seconds < 3600) {
        const qint64 minutes = qMax<qint64>(1, seconds / 60);
        return pluralUnit(QStringLiteral("minute"), minutes);
    }

    if (local.date() == now.date())
        return translatedText(QStringLiteral("Today")) + QStringLiteral(", ") + formatTime(utc);
    if (local.date() == now.date().addDays(-1))
        return translatedText(QStringLiteral("Yesterday")) + QStringLiteral(", ") + formatTime(utc);

    const qint64 days = local.date().daysTo(now.date());
    if (days > 1 && days < 7)
        return pluralUnit(QStringLiteral("day"), days);

    return applyDigits(CalendarFormatter::formatDate(
        utc, timeZone(), localeName(), calendar(),
        local.date().year() == now.date().year() ? QStringLiteral("dMonth")
                                                 : QStringLiteral("dmy")));
}

QString LocalizationManager::number(double value, int decimals) const
{
    const int places = qBound(0, decimals, 6);
    const bool negative = value < 0;
    QString raw = QString::number(qAbs(value), 'f', places);

    QString integerPart = raw;
    QString fractionPart;
    const int dot = raw.indexOf(QLatin1Char('.'));
    if (dot >= 0) {
        integerPart = raw.left(dot);
        fractionPart = raw.mid(dot + 1);
    }

    if (useGrouping() && !thousandsSeparator().isEmpty()) {
        QString grouped;
        int count = 0;
        for (int index = integerPart.size() - 1; index >= 0; --index) {
            grouped.prepend(integerPart.at(index));
            ++count;
            if (count % 3 == 0 && index > 0)
                grouped.prepend(thousandsSeparator());
        }
        integerPart = grouped;
    }

    QString result = integerPart;
    if (places > 0)
        result += decimalSeparator() + fractionPart;
    if (negative)
        result.prepend(QLatin1Char('-'));
    return applyDigits(result);
}

QString LocalizationManager::integer(qint64 value) const
{
    return number(static_cast<double>(value), 0);
}

QString LocalizationManager::percent(double value) const
{
    const QString sign = (language() == QStringLiteral("fa")
                          || language() == QStringLiteral("ar")
                          || language() == QStringLiteral("ur"))
        ? QString::fromUtf8("\xD9\xAA") : QStringLiteral("%");
    return number(value, 0) + sign;
}

QString LocalizationManager::fileSize(qint64 bytes) const
{
    const double kb = 1024.0;
    if (bytes < static_cast<qint64>(kb))
        return number(static_cast<double>(bytes), 0) + QStringLiteral(" ")
            + translatedText(QStringLiteral("B"));
    const double valueKb = bytes / kb;
    if (valueKb < kb)
        return number(valueKb, 1) + QStringLiteral(" ") + translatedText(QStringLiteral("KB"));
    const double valueMb = valueKb / kb;
    if (valueMb < kb)
        return number(valueMb, 1) + QStringLiteral(" ") + translatedText(QStringLiteral("MB"));
    return number(valueMb / kb, 1) + QStringLiteral(" ") + translatedText(QStringLiteral("GB"));
}

QString LocalizationManager::currency(double value, int decimals) const
{
    return number(value, decimals) + QStringLiteral(" ") + currencySymbol();
}

QString LocalizationManager::weekNumber(const QDateTime &utc) const
{
    return applyDigits(QString::number(CalendarFormatter::weekNumber(
        utc, timeZone(), localeName(), weekNumbering() == QStringLiteral("iso"))));
}

QString LocalizationManager::weekNumberLabel(const QDateTime &utc) const
{
    return applyDigits(translatedText(QStringLiteral("Week %1")).arg(weekNumber(utc)));
}

QString LocalizationManager::monthName(int month) const
{
    const QStringList names = monthNames();
    if (month >= 1 && month <= names.size())
        return names.at(month - 1);
    return QString();
}

QString LocalizationManager::weekdayName(int qtDayOfWeek) const
{
    const QStringList names = weekdayNames();
    if (qtDayOfWeek >= 1 && qtDayOfWeek <= names.size())
        return names.at(qtDayOfWeek - 1);
    return QString();
}

QStringList LocalizationManager::monthNames() const
{
    return CalendarFormatter::monthNames(timeZone(), localeName(), calendar());
}

QStringList LocalizationManager::weekdayNames() const
{
    return CalendarFormatter::weekdayNames(timeZone(), localeName());
}

QString LocalizationManager::previewShortDate() const
{
    return formatShortDate(QDateTime::currentDateTimeUtc());
}

QString LocalizationManager::previewLongDate() const
{
    return formatLongDate(QDateTime::currentDateTimeUtc());
}

QString LocalizationManager::previewTime() const
{
    return formatTime(QDateTime::currentDateTimeUtc());
}

QString LocalizationManager::previewNumber() const
{
    return number(1234567.89, 2);
}

QString LocalizationManager::previewCurrency() const
{
    return currency(1234.56, 2);
}

QString LocalizationManager::previewWeek() const
{
    return weekNumberLabel(QDateTime::currentDateTimeUtc());
}

QString LocalizationManager::translate(const QString &id) const
{
    return translatedText(id);
}

int LocalizationManager::revision() const
{
    return m_revision;
}

QString LocalizationManager::localeName() const
{
    QString name = m_language;
    name.replace(QLatin1Char('-'), QLatin1Char('_'));
    const QString territory = region();
    if (!territory.isEmpty())
        name += QLatin1Char('_') + territory;
    return name;
}

QString LocalizationManager::localized(const char *id) const
{
    return QCoreApplication::translate("", id);
}

QString LocalizationManager::pluralUnit(const QString &unit, qint64 value) const
{
    QString category = QStringLiteral("other");
    const qint64 abs = qAbs(value);
    const qint64 mod10 = abs % 10;
    const qint64 mod100 = abs % 100;

    if (m_language == QStringLiteral("ru") || m_language == QStringLiteral("uk")) {
        if (mod10 == 1 && mod100 != 11)
            category = QStringLiteral("one");
        else if (mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14))
            category = QStringLiteral("few");
        else
            category = QStringLiteral("many");
    } else if (m_language == QStringLiteral("pl")) {
        if (abs == 1)
            category = QStringLiteral("one");
        else if (mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14))
            category = QStringLiteral("few");
        else
            category = QStringLiteral("many");
    } else if (m_language == QStringLiteral("ar")) {
        if (abs == 1)
            category = QStringLiteral("one");
        else if (abs == 2)
            category = QStringLiteral("two");
        else if (mod100 >= 3 && mod100 <= 10)
            category = QStringLiteral("few");
        else
            category = QStringLiteral("other");
    } else if (abs == 1) {
        category = QStringLiteral("one");
    }

    const QString key = unit + QLatin1Char('.') + category;
    const QByteArray keyUtf8 = key.toUtf8();
    QString text = QCoreApplication::translate("", keyUtf8.constData());
    if (text == key) {
        const QString otherKey = unit + QStringLiteral(".other");
        const QByteArray otherUtf8 = otherKey.toUtf8();
        text = QCoreApplication::translate("", otherUtf8.constData());
        if (text == otherKey)
            text = (unit == QStringLiteral("minute"))
                ? QStringLiteral("%1 minutes ago") : QStringLiteral("%1 days ago");
    }
    // Some languages express "one minute ago" or "two days ago" without a
    // numeral. Only substitute when the translated string actually has %1.
    if (text.contains(QStringLiteral("%1")))
        text = text.arg(number(static_cast<double>(value), 0));
    return applyDigits(text);
}

QString LocalizationManager::applyDigits(const QString &text) const
{
    if (text.isEmpty())
        return text;

    const QString system = effectiveNumberingSystem();
    const ushort targetZero = system == QStringLiteral("arab")
        ? 0x0660
        : system == QStringLiteral("arabext") ? 0x06F0 : 0x0030;

    QString result;
    result.reserve(text.size());
    for (const QChar character : text) {
        const ushort code = character.unicode();
        int value = -1;
        if (code >= 0x0030 && code <= 0x0039)
            value = code - 0x0030;
        else if (code >= 0x0660 && code <= 0x0669)
            value = code - 0x0660;
        else if (code >= 0x06F0 && code <= 0x06F9)
            value = code - 0x06F0;

        if (value >= 0)
            result.append(QChar(static_cast<ushort>(targetZero + value)));
        else
            result.append(character);
    }
    return result;
}

void LocalizationManager::applyTranslator()
{
    if (m_translator) {
        QCoreApplication::removeTranslator(m_translator);
        delete m_translator;
        m_translator = nullptr;
    }

    if (m_language != QStringLiteral("en")) {
        auto *translator = new QTranslator(this);
        const QString path = QStringLiteral(":/resources/i18n/modernnotes_%1.qm").arg(m_language);
        if (translator->load(path)) {
            m_translator = translator;
            QCoreApplication::installTranslator(translator);
        } else {
            delete translator;
        }
    }
}

void LocalizationManager::applyApplicationDirection()
{
    if (QGuiApplication *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        gui->setLayoutDirection(rtl() ? Qt::RightToLeft : Qt::LeftToRight);

    QString name = m_language;
    name.replace(QLatin1Char('-'), QLatin1Char('_'));
    QLocale locale(name);
    if (locale.language() != QLocale::AnyLanguage)
        QLocale::setDefault(locale);
}

void LocalizationManager::loadCoverage()
{
    QFile file(QStringLiteral(":/resources/i18n/coverage.json"));
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject())
        return;
    const QJsonObject languagesObject = document.object().value(QStringLiteral("languages")).toObject();
    for (auto it = languagesObject.begin(); it != languagesObject.end(); ++it)
        m_coverage.insert(it.key(), it.value().toVariant());
}
