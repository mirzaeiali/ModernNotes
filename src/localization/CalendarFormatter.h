#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include <memory>

class QSettings;
class QTranslator;

/**
 * Calendar-aware date, time and number formatting.
 *
 * This file deliberately contains no UI and no settings persistence: it is a
 * pure formatting layer. Qt's QCalendar only implements a handful of
 * calendars, so the non-Gregorian calendars are delegated to the ICU library
 * that Qt itself already depends on. All timestamps passed in are UTC; the
 * formatter converts them to the selected display time zone without touching
 * the stored value.
 */
namespace CalendarFormatter {

struct CalendarOption
{
    QString id;
    QString icuId;
    QString label;
};

QString icuCalendarId(const QString &calendarId);

/** Localized display name for an ISO 3166 territory, e.g. "ایالات متحده". */
QString territoryName(const QString &territoryCode, const QString &localeName);

/** Locale name understood by ICU, e.g. "fa_IR@calendar=persian". */
QString icuLocaleName(const QString &language, const QString &region,
                      const QString &calendarId);

QString formatDate(const QDateTime &utc, const QString &timeZoneId,
                   const QString &localeName, const QString &calendarId,
                   const QString &style);
QString formatTime(const QDateTime &utc, const QString &timeZoneId,
                   const QString &localeName, bool use24Hour, bool showSeconds);
QString formatDateTime(const QDateTime &utc, const QString &timeZoneId,
                       const QString &localeName, const QString &calendarId,
                       const QString &dateStyle, bool use24Hour,
                       bool showSeconds);

QStringList monthNames(const QString &timeZoneId, const QString &localeName,
                       const QString &calendarId);
QStringList weekdayNames(const QString &timeZoneId, const QString &localeName);

int firstDayOfWeek(const QString &timeZoneId, const QString &localeName);
int weekNumber(const QDateTime &utc, const QString &timeZoneId,
               const QString &localeName, bool iso);

QString timeZoneOffsetLabel(const QString &timeZoneId);

} // namespace CalendarFormatter
