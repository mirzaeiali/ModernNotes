#include "utils/PersianDate.h"

#include <QCalendar>
#include <QLocale>

namespace {

const QStringList &persianMonthNames()
{
    static const QStringList months = {
        QStringLiteral("فروردین"), QStringLiteral("اردیبهشت"), QStringLiteral("خرداد"),
        QStringLiteral("تیر"), QStringLiteral("مرداد"), QStringLiteral("شهریور"),
        QStringLiteral("مهر"), QStringLiteral("آبان"), QStringLiteral("آذر"),
        QStringLiteral("دی"), QStringLiteral("بهمن"), QStringLiteral("اسفند")
    };
    return months;
}

const QStringList &persianDayNames()
{
    // Indexed by QDate::dayOfWeek(): 1 = Monday ... 7 = Sunday.
    static const QStringList days = {
        QString(),
        QStringLiteral("دوشنبه"), QStringLiteral("سه‌شنبه"), QStringLiteral("چهارشنبه"),
        QStringLiteral("پنجشنبه"), QStringLiteral("جمعه"), QStringLiteral("شنبه"),
        QStringLiteral("یکشنبه")
    };
    return days;
}

QCalendar persianCalendar()
{
    return QCalendar(QCalendar::System::Jalali);
}

struct PersianParts
{
    int year = 0;
    int month = 0;
    int day = 0;
    bool valid = false;
};

PersianParts partsOf(const QDate &gregorian)
{
    PersianParts parts;
    if (!gregorian.isValid())
        return parts;

    const QCalendar::YearMonthDay ymd = persianCalendar().partsFromDate(gregorian);
    if (ymd.year <= 0 || ymd.month <= 0 || ymd.day <= 0)
        return parts;

    parts.year = ymd.year;
    parts.month = ymd.month;
    parts.day = ymd.day;
    parts.valid = true;
    return parts;
}

QString monthName(int month)
{
    if (month < 1 || month > 12)
        return QString();
    return persianMonthNames().at(month - 1);
}

QString formatDate(const QDate &gregorian, bool withWeekday, bool withYear)
{
    const PersianParts parts = partsOf(gregorian);
    if (!parts.valid)
        return QString();

    QStringList chunks;
    if (withWeekday)
        chunks.append(persianDayNames().value(gregorian.dayOfWeek()));
    chunks.append(PersianDate::toPersianDigits(QString::number(parts.day)));
    chunks.append(monthName(parts.month));
    if (withYear)
        chunks.append(PersianDate::toPersianDigits(QString::number(parts.year)));

    return chunks.join(QLatin1Char(' '));
}

QString clockLabel(const QTime &time)
{
    return PersianDate::toPersianDigits(time.toString(QStringLiteral("HH:mm")));
}

QString persianNumber(qlonglong value)
{
    return PersianDate::toPersianDigits(QString::number(value));
}

} // namespace

namespace PersianDate {

QString toPersianDigits(const QString &value)
{
    static const QChar latin[] = {
        QLatin1Char('0'), QLatin1Char('1'), QLatin1Char('2'), QLatin1Char('3'), QLatin1Char('4'),
        QLatin1Char('5'), QLatin1Char('6'), QLatin1Char('7'), QLatin1Char('8'), QLatin1Char('9')
    };
    static const QChar persian[] = {
        QChar(0x06F0), QChar(0x06F1), QChar(0x06F2), QChar(0x06F3), QChar(0x06F4),
        QChar(0x06F5), QChar(0x06F6), QChar(0x06F7), QChar(0x06F8), QChar(0x06F9)
    };

    QString result;
    result.reserve(value.size());
    for (const QChar character : value) {
        bool replaced = false;
        for (int i = 0; i < 10; ++i) {
            if (character == latin[i]) {
                result.append(persian[i]);
                replaced = true;
                break;
            }
        }
        if (!replaced)
            result.append(character);
    }
    return result;
}

QString isoNow()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

QString shortDate(const QDateTime &utc)
{
    if (!utc.isValid())
        return QString();

    return formatDate(utc.toLocalTime().date(), false, true);
}

QString fullDate(const QDateTime &utc)
{
    if (!utc.isValid())
        return QString();

    const QDateTime local = utc.toLocalTime();
    const QString datePart = formatDate(local.date(), true, true);
    if (datePart.isEmpty())
        return QString();

    return QStringLiteral("%1، ساعت %2").arg(datePart, clockLabel(local.time()));
}

QString relativeLabel(const QDateTime &utc)
{
    if (!utc.isValid())
        return QString();

    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime local = utc.toLocalTime();
    const qint64 seconds = local.secsTo(now);
    const QString timePart = clockLabel(local.time());

    if (seconds < 60 && seconds >= 0)
        return QStringLiteral("همین حالا");

    if (seconds < 3600 && seconds >= 0) {
        const qlonglong minutes = qMax<qlonglong>(1, seconds / 60);
        return QStringLiteral("%1 دقیقه پیش").arg(persianNumber(minutes));
    }

    const QDate today = now.date();
    const QDate date = local.date();
    if (date == today)
        return QStringLiteral("امروز، %1").arg(timePart);
    if (date == today.addDays(-1))
        return QStringLiteral("دیروز، %1").arg(timePart);

    const qint64 days = date.daysTo(today);
    if (days > 1 && days < 7)
        return QStringLiteral("%1 روز پیش").arg(persianNumber(days));

    const PersianParts parts = partsOf(date);
    const PersianParts todayParts = partsOf(today);
    if (!parts.valid)
        return QString();

    if (parts.year == todayParts.year)
        return formatDate(date, false, false);
    return formatDate(date, false, true);
}

QString humanFileSize(qint64 bytes)
{
    const double kb = 1024.0;
    if (bytes < static_cast<qint64>(kb))
        return QStringLiteral("%1 بایت").arg(persianNumber(bytes));

    const double valueKb = bytes / kb;
    if (valueKb < kb)
        return QStringLiteral("%1 کیلوبایت").arg(toPersianDigits(QString::number(valueKb, 'f', 1)));

    const double valueMb = valueKb / kb;
    if (valueMb < kb)
        return QStringLiteral("%1 مگابایت").arg(toPersianDigits(QString::number(valueMb, 'f', 1)));

    return QStringLiteral("%1 گیگابایت").arg(toPersianDigits(QString::number(valueMb / kb, 'f', 1)));
}

} // namespace PersianDate
