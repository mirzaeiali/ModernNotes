#include "localization/CalendarFormatter.h"

#include <QDate>
#include <QTimeZone>

#include <unicode/ucal.h>
#include <unicode/udat.h>
#include <unicode/uloc.h>
#include <unicode/ustring.h>

#include <vector>

namespace {

constexpr int kBufferSize = 512;

UErrorCode ok()
{
    return U_ZERO_ERROR;
}

UChar *toUChar(const QString &text, std::vector<UChar> &storage)
{
    const QByteArray utf8 = text.toUtf8();
    storage.assign(static_cast<size_t>(utf8.size()) + 2, 0);
    UErrorCode status = U_ZERO_ERROR;
    int32_t length = 0;
    u_strFromUTF8(storage.data(), static_cast<int32_t>(storage.size()), &length,
                  utf8.constData(), utf8.size(), &status);
    if (U_FAILURE(status))
        storage[0] = 0;
    return storage.data();
}

QString fromUChar(const UChar *text, int32_t length)
{
    return QString(reinterpret_cast<const QChar *>(text), length);
}

QString formatWithPattern(qint64 millis, const QString &timeZoneId,
                          const QString &localeName, const QString &pattern)
{
    std::vector<UChar> timeZone;
    std::vector<UChar> locale;
    std::vector<UChar> patternBuffer;
    const bool hasTimeZone = !timeZoneId.isEmpty();
    UErrorCode status = U_ZERO_ERROR;

    // UDAT_NONE selects the locale's default date/time style rather than the
    // supplied pattern on some ICU builds. UDAT_PATTERN is required to apply
    // the custom pattern for every field.
    UDateFormat *format = udat_open(
        UDAT_PATTERN, UDAT_PATTERN,
        localeName.toUtf8().constData(),
        hasTimeZone ? toUChar(timeZoneId, timeZone) : nullptr, -1,
        toUChar(pattern, patternBuffer), -1, &status);
    if (U_FAILURE(status) || !format)
        return QString();

    UChar output[kBufferSize];
    status = U_ZERO_ERROR;
    const int32_t length = udat_format(format, static_cast<UDate>(millis),
                                       output, kBufferSize, nullptr, &status);
    udat_close(format);
    if (U_FAILURE(status) || length <= 0)
        return QString();
    return fromUChar(output, qMin<int32_t>(length, kBufferSize));
}

QString formatWithStyle(qint64 millis, const QString &timeZoneId,
                        const QString &localeName,
                        UDateFormatStyle dateStyle)
{
    std::vector<UChar> timeZone;
    std::vector<UChar> locale;
    const bool hasTimeZone = !timeZoneId.isEmpty();
    UErrorCode status = U_ZERO_ERROR;

    UDateFormat *format = udat_open(
        UDAT_NONE, dateStyle,
        localeName.toUtf8().constData(),
        hasTimeZone ? toUChar(timeZoneId, timeZone) : nullptr, -1,
        nullptr, 0, &status);
    if (U_FAILURE(status) || !format)
        return QString();

    UChar output[kBufferSize];
    status = U_ZERO_ERROR;
    const int32_t length = udat_format(format, static_cast<UDate>(millis),
                                       output, kBufferSize, nullptr, &status);
    udat_close(format);
    if (U_FAILURE(status) || length <= 0)
        return QString();
    return fromUChar(output, qMin<int32_t>(length, kBufferSize));
}

QString datePattern(const QString &style)
{
    if (style == QStringLiteral("dmy"))
        return QStringLiteral("d MMM y");
    if (style == QStringLiteral("mdy"))
        return QStringLiteral("MMM d, y");
    if (style == QStringLiteral("ymd"))
        return QStringLiteral("y-MM-dd");
    if (style == QStringLiteral("dmyLong"))
        return QStringLiteral("EEEE d MMMM y");
    if (style == QStringLiteral("mdyLong"))
        return QStringLiteral("EEEE, MMMM d, y");
    if (style == QStringLiteral("ymdLong"))
        return QStringLiteral("EEEE, y MMMM d");
    if (style == QStringLiteral("dMonth"))
        return QStringLiteral("d MMM");
    if (style == QStringLiteral("monthDay"))
        return QStringLiteral("MMM d");
    return QString();
}

QString symbol(UDateFormat *format, UDateFormatSymbolType type, int32_t index)
{
    UChar buffer[kBufferSize];
    UErrorCode status = U_ZERO_ERROR;
    const int32_t length = udat_getSymbols(format, type, index, buffer,
                                           kBufferSize, &status);
    if (U_FAILURE(status) || length <= 0)
        return QString();
    return fromUChar(buffer, qMin<int32_t>(length, kBufferSize));
}

} // namespace

namespace CalendarFormatter {

QString icuCalendarId(const QString &calendarId)
{
    if (calendarId == QStringLiteral("persian") || calendarId == QStringLiteral("jalali"))
        return QStringLiteral("persian");
    if (calendarId == QStringLiteral("islamic"))
        return QStringLiteral("islamic");
    if (calendarId == QStringLiteral("islamic-civil"))
        return QStringLiteral("islamic-civil");
    if (calendarId == QStringLiteral("hebrew"))
        return QStringLiteral("hebrew");
    if (calendarId == QStringLiteral("chinese"))
        return QStringLiteral("chinese");
    if (calendarId == QStringLiteral("japanese"))
        return QStringLiteral("japanese");
    if (calendarId == QStringLiteral("buddhist"))
        return QStringLiteral("buddhist");
    if (calendarId == QStringLiteral("indian"))
        return QStringLiteral("indian");
    return QStringLiteral("gregory");
}

QString territoryName(const QString &territoryCode, const QString &localeName)
{
    if (territoryCode.isEmpty())
        return QString();
    const QByteArray code = (QStringLiteral("und_") + territoryCode).toUtf8();
    QByteArray locale = localeName.toUtf8();
    locale.replace('-', '_');
    UErrorCode status = U_ZERO_ERROR;
    int32_t needed = uloc_getDisplayCountry(code.constData(), locale.constData(),
                                            nullptr, 0, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status))
        return QString();
    status = U_ZERO_ERROR;
    std::vector<UChar> buffer(static_cast<size_t>(needed) + 2, 0);
    int32_t length = uloc_getDisplayCountry(code.constData(), locale.constData(),
                                            buffer.data(),
                                            static_cast<int32_t>(buffer.size()),
                                            &status);
    if (U_FAILURE(status) || length <= 0)
        return QString();
    return fromUChar(buffer.data(), static_cast<int32_t>(
                                      u_strlen(buffer.data())));
}

QString icuLocaleName(const QString &language, const QString &region,
                      const QString &calendarId)
{
    QString name = language;
    name.replace(QLatin1Char('-'), QLatin1Char('_'));
    if (!region.isEmpty())
        name += QLatin1Char('_') + region;
    name += QStringLiteral("@calendar=") + icuCalendarId(calendarId);
    return name;
}

QString formatDate(const QDateTime &utc, const QString &timeZoneId,
                   const QString &localeName, const QString &calendarId,
                   const QString &style)
{
    if (!utc.isValid())
        return QString();

    const qint64 millis = utc.toMSecsSinceEpoch();
    const QString locale = icuLocaleName(localeName, QString(), calendarId);
    const QString pattern = datePattern(style);
    if (!pattern.isEmpty())
        return formatWithPattern(millis, timeZoneId, locale, pattern);

    if (style == QStringLiteral("long") || style == QStringLiteral("full"))
        return formatWithStyle(millis, timeZoneId, locale, UDAT_FULL);
    if (style == QStringLiteral("medium"))
        return formatWithStyle(millis, timeZoneId, locale, UDAT_MEDIUM);
    return formatWithStyle(millis, timeZoneId, locale, UDAT_SHORT);
}

QString formatTime(const QDateTime &utc, const QString &timeZoneId,
                   const QString &localeName, bool use24Hour, bool showSeconds)
{
    if (!utc.isValid())
        return QString();

    QString pattern;
    if (use24Hour)
        pattern = showSeconds ? QStringLiteral("HH:mm:ss") : QStringLiteral("HH:mm");
    else
        pattern = showSeconds ? QStringLiteral("h:mm:ss a") : QStringLiteral("h:mm a");

    return formatWithPattern(utc.toMSecsSinceEpoch(), timeZoneId,
                             icuLocaleName(localeName, QString(), QStringLiteral("gregorian")),
                             pattern);
}

QString formatDateTime(const QDateTime &utc, const QString &timeZoneId,
                       const QString &localeName, const QString &calendarId,
                       const QString &dateStyle, bool use24Hour,
                       bool showSeconds)
{
    const QString date = formatDate(utc, timeZoneId, localeName, calendarId, dateStyle);
    const QString time = formatTime(utc, timeZoneId, localeName, use24Hour, showSeconds);
    if (date.isEmpty())
        return time;
    if (time.isEmpty())
        return date;
    return date + QStringLiteral("  ") + time;
}

QStringList monthNames(const QString &timeZoneId, const QString &localeName,
                       const QString &calendarId)
{
    std::vector<UChar> timeZone;
    std::vector<UChar> locale;
    const bool hasTimeZone = !timeZoneId.isEmpty();
    UErrorCode status = U_ZERO_ERROR;

    UDateFormat *format = udat_open(
        UDAT_NONE, UDAT_NONE,
        icuLocaleName(localeName, QString(), calendarId).toUtf8().constData(),
        hasTimeZone ? toUChar(timeZoneId, timeZone) : nullptr, -1,
        nullptr, 0, &status);
    if (U_FAILURE(status) || !format)
        return {};

    QStringList names;
    const int32_t count = qBound(0, udat_countSymbols(format, UDAT_MONTHS), 13);
    for (int32_t index = 0; index < count; ++index) {
        const QString value = symbol(format, UDAT_MONTHS, index);
        if (!value.isEmpty())
            names.append(value);
    }
    udat_close(format);
    return names;
}

QStringList weekdayNames(const QString &timeZoneId, const QString &localeName)
{
    std::vector<UChar> timeZone;
    std::vector<UChar> locale;
    const bool hasTimeZone = !timeZoneId.isEmpty();
    UErrorCode status = U_ZERO_ERROR;

    UDateFormat *format = udat_open(
        UDAT_NONE, UDAT_NONE,
        icuLocaleName(localeName, QString(), QStringLiteral("gregorian")).toUtf8().constData(),
        hasTimeZone ? toUChar(timeZoneId, timeZone) : nullptr, -1,
        nullptr, 0, &status);
    if (U_FAILURE(status) || !format)
        return {};

    QStringList names;
    // ICU weekdays are indexed 1 = Sunday ... 7 = Saturday. Report them in
    // Qt's Monday-first order.
    static const int icuIndexForQtDay[] = { 2, 3, 4, 5, 6, 7, 1 };
    for (int day = 0; day < 7; ++day) {
        const QString value = symbol(format, UDAT_WEEKDAYS, icuIndexForQtDay[day]);
        names.append(value);
    }
    udat_close(format);
    return names;
}

int firstDayOfWeek(const QString &timeZoneId, const QString &localeName)
{
    std::vector<UChar> timeZone;
    std::vector<UChar> locale;
    const bool hasTimeZone = !timeZoneId.isEmpty();
    UErrorCode status = U_ZERO_ERROR;

    UCalendar *calendar = ucal_open(
        hasTimeZone ? toUChar(timeZoneId, timeZone) : nullptr, -1,
        localeName.toUtf8().constData(), UCAL_DEFAULT, &status);
    if (U_FAILURE(status) || !calendar)
        return 1;

    const int32_t icuDay = ucal_getAttribute(calendar, UCAL_FIRST_DAY_OF_WEEK);
    ucal_close(calendar);
    if (icuDay < 1 || icuDay > 7)
        return 1;
    return icuDay == 1 ? 7 : icuDay - 1;
}

int weekNumber(const QDateTime &utc, const QString &timeZoneId,
               const QString &localeName, bool iso)
{
    if (!utc.isValid())
        return 0;

    if (iso) {
        const QTimeZone zone(timeZoneId.toUtf8());
        const QDate date = utc.toTimeZone(zone.isValid() ? zone : QTimeZone::systemTimeZone())
                               .date();
        int year = 0;
        return date.weekNumber(&year);
    }

    std::vector<UChar> timeZone;
    std::vector<UChar> locale;
    const bool hasTimeZone = !timeZoneId.isEmpty();
    UErrorCode status = U_ZERO_ERROR;

    UCalendar *calendar = ucal_open(
        hasTimeZone ? toUChar(timeZoneId, timeZone) : nullptr, -1,
        localeName.toUtf8().constData(), UCAL_DEFAULT, &status);
    if (U_FAILURE(status) || !calendar)
        return 0;

    status = U_ZERO_ERROR;
    ucal_setMillis(calendar, static_cast<UDate>(utc.toMSecsSinceEpoch()), &status);
    const int32_t week = ucal_get(calendar, UCAL_WEEK_OF_YEAR, &status);
    ucal_close(calendar);
    return U_FAILURE(status) ? 0 : week;
}

QString timeZoneOffsetLabel(const QString &timeZoneId)
{
    QTimeZone zone(timeZoneId.toUtf8());
    if (!zone.isValid())
        zone = QTimeZone::systemTimeZone();

    const int offset = QDateTime::currentDateTimeUtc().toTimeZone(zone).offsetFromUtc();
    if (offset == 0)
        return QStringLiteral("UTC");

    const bool negative = offset < 0;
    const int absolute = qAbs(offset);
    const int hours = absolute / 3600;
    const int minutes = (absolute % 3600) / 60;
    return QStringLiteral("UTC%1%2:%3")
        .arg(negative ? QStringLiteral("-") : QStringLiteral("+"))
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(minutes, 2, 10, QLatin1Char('0'));
}

} // namespace CalendarFormatter
