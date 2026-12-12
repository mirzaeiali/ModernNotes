#pragma once

#include <QDateTime>
#include <QString>

/**
 * Persian-first formatting helpers.
 *
 * Dates are stored in UTC inside SQLite and rendered in the user's local time
 * using the Persian (Jalali) calendar and Persian digits.
 */
namespace PersianDate {

QString toPersianDigits(const QString &value);
QString isoNow();

/** e.g. "۱۷ آذر ۱۴۰۵" */
QString shortDate(const QDateTime &utc);

/** e.g. "سه‌شنبه ۱۷ آذر ۱۴۰۵، ساعت ۱۴:۲۰" */
QString fullDate(const QDateTime &utc);

/** Relative, human friendly label used in note lists. */
QString relativeLabel(const QDateTime &utc);

/** e.g. "۱٫۲ مگابایت" */
QString humanFileSize(qint64 bytes);

} // namespace PersianDate
