#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class QSettings;
class QTranslator;

/**
 * Central localization service.
 *
 * Responsibilities:
 *  - keep the language, region, calendar, date/time, number, time-zone and
 *    currency preferences independent of one another;
 *  - install/remove the Qt translator when the UI language changes;
 *  - provide calendar-aware, non-destructive formatting of UTC timestamps;
 *  - expose the settings and formatters to QML;
 *  - report honest translation coverage per language.
 */
class LocalizationManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString languageName READ languageName NOTIFY languageChanged)
    Q_PROPERTY(bool rtl READ rtl NOTIFY languageChanged)
    Q_PROPERTY(QString region READ region WRITE setRegion NOTIFY regionChanged)
    Q_PROPERTY(QString regionName READ regionName NOTIFY regionChanged)
    Q_PROPERTY(QString calendar READ calendar WRITE setCalendar NOTIFY calendarChanged)
    Q_PROPERTY(QString calendarName READ calendarName NOTIFY calendarChanged)
    Q_PROPERTY(QString numberingSystem READ numberingSystem WRITE setNumberingSystem NOTIFY numberFormatChanged)
    Q_PROPERTY(QString decimalSeparator READ decimalSeparator WRITE setDecimalSeparator NOTIFY numberFormatChanged)
    Q_PROPERTY(QString thousandsSeparator READ thousandsSeparator WRITE setThousandsSeparator NOTIFY numberFormatChanged)
    Q_PROPERTY(bool useGrouping READ useGrouping WRITE setUseGrouping NOTIFY numberFormatChanged)
    Q_PROPERTY(QString currencyCode READ currencyCode WRITE setCurrencyCode NOTIFY numberFormatChanged)
    Q_PROPERTY(QString currencySymbol READ currencySymbol NOTIFY numberFormatChanged)
    Q_PROPERTY(QString shortDateStyle READ shortDateStyle WRITE setShortDateStyle NOTIFY dateTimeChanged)
    Q_PROPERTY(QString longDateStyle READ longDateStyle WRITE setLongDateStyle NOTIFY dateTimeChanged)
    Q_PROPERTY(bool use24HourTime READ use24HourTime WRITE setUse24HourTime NOTIFY dateTimeChanged)
    Q_PROPERTY(bool showSeconds READ showSeconds WRITE setShowSeconds NOTIFY dateTimeChanged)
    Q_PROPERTY(QString timeZone READ timeZone WRITE setTimeZone NOTIFY timeZoneChanged)
    Q_PROPERTY(QString timeZoneLabel READ timeZoneLabel NOTIFY timeZoneChanged)
    Q_PROPERTY(int firstDayOfWeek READ firstDayOfWeek WRITE setFirstDayOfWeek NOTIFY weekChanged)
    Q_PROPERTY(QString firstDayName READ firstDayName NOTIFY weekChanged)
    Q_PROPERTY(QString weekNumbering READ weekNumbering WRITE setWeekNumbering NOTIFY weekChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

    Q_PROPERTY(QVariantList languages READ languages CONSTANT)
    Q_PROPERTY(QVariantList regions READ regions CONSTANT)
    Q_PROPERTY(QVariantList calendars READ calendars CONSTANT)
    Q_PROPERTY(QVariantList numberingSystems READ numberingSystems CONSTANT)
    Q_PROPERTY(QVariantList dateStyles READ dateStyles CONSTANT)
    Q_PROPERTY(QVariantList weekNumberingOptions READ weekNumberingOptions CONSTANT)
    Q_PROPERTY(QVariantList timeZones READ timeZones CONSTANT)

public:
    explicit LocalizationManager(QObject *parent = nullptr);
    ~LocalizationManager() override;

    QString language() const;
    void setLanguage(const QString &code);

    QString languageName() const;
    bool rtl() const;

    QString region() const;
    void setRegion(const QString &code);
    QString regionName() const;

    QString calendar() const;
    void setCalendar(const QString &id);
    QString calendarName() const;

    QString numberingSystem() const;
    void setNumberingSystem(const QString &id);
    QString decimalSeparator() const;
    void setDecimalSeparator(const QString &separator);
    QString thousandsSeparator() const;
    void setThousandsSeparator(const QString &separator);
    bool useGrouping() const;
    void setUseGrouping(bool enabled);
    QString currencyCode() const;
    void setCurrencyCode(const QString &code);
    QString currencySymbol() const;

    QString shortDateStyle() const;
    void setShortDateStyle(const QString &style);
    QString longDateStyle() const;
    void setLongDateStyle(const QString &style);
    bool use24HourTime() const;
    void setUse24HourTime(bool enabled);
    bool showSeconds() const;
    void setShowSeconds(bool enabled);

    QString timeZone() const;
    void setTimeZone(const QString &id);
    QString timeZoneLabel() const;

    int firstDayOfWeek() const;
    void setFirstDayOfWeek(int day);
    QString firstDayName() const;
    QString weekNumbering() const;
    void setWeekNumbering(const QString &value);

    QVariantList languages() const;
    QVariantList regions() const;
    QVariantList calendars() const;
    QVariantList numberingSystems() const;
    QVariantList dateStyles() const;
    QVariantList weekNumberingOptions() const;
    QVariantList timeZones() const;
    int revision() const;

    Q_INVOKABLE QString languageNativeName(const QString &code) const;
    Q_INVOKABLE bool isRtlLanguage(const QString &code) const;
    Q_INVOKABLE double coverageFor(const QString &code) const;
    Q_INVOKABLE QString coverageText(const QString &code) const;

    Q_INVOKABLE QString formatShortDate(const QDateTime &utc) const;
    Q_INVOKABLE QString formatLongDate(const QDateTime &utc) const;
    Q_INVOKABLE QString formatTime(const QDateTime &utc) const;
    Q_INVOKABLE QString formatDateTime(const QDateTime &utc) const;
    Q_INVOKABLE QString relativeLabel(const QDateTime &utc) const;

    Q_INVOKABLE QString number(double value, int decimals = 0) const;
    Q_INVOKABLE QString integer(qint64 value) const;
    Q_INVOKABLE QString percent(double value) const;
    Q_INVOKABLE QString fileSize(qint64 bytes) const;
    Q_INVOKABLE QString currency(double value, int decimals = 2) const;
    Q_INVOKABLE QString weekNumber(const QDateTime &utc) const;
    Q_INVOKABLE QString weekNumberLabel(const QDateTime &utc) const;

    Q_INVOKABLE QString monthName(int month) const;
    Q_INVOKABLE QString weekdayName(int qtDayOfWeek) const;
    Q_INVOKABLE QStringList monthNames() const;
    Q_INVOKABLE QStringList weekdayNames() const;

    Q_INVOKABLE QString previewShortDate() const;
    Q_INVOKABLE QString previewLongDate() const;
    Q_INVOKABLE QString previewTime() const;
    Q_INVOKABLE QString previewNumber() const;
    Q_INVOKABLE QString previewCurrency() const;
    Q_INVOKABLE QString previewWeek() const;

    Q_INVOKABLE QString translate(const QString &id) const;

signals:
    void languageChanged();
    void regionChanged();
    void calendarChanged();
    void numberFormatChanged();
    void dateTimeChanged();
    void timeZoneChanged();
    void weekChanged();
    void revisionChanged();

    /** Emitted after a new translator has been installed. */
    void retranslate();

private:
    QString storedString(const QString &key, const QString &fallback = QString()) const;
    void storeString(const QString &key, const QString &value);
    QString localeName() const;
    QString effectiveNumberingSystem() const;
    QString localeDecimalSeparator() const;
    QString localeThousandsSeparator() const;
    QString defaultRegion() const;
    QString defaultCurrencyCode() const;
    QString localized(const char *id) const;
    QString pluralUnit(const QString &unit, qint64 value) const;
    QString applyDigits(const QString &text) const;
    void applyTranslator();
    void applyApplicationDirection();
    void loadCoverage();

    mutable QSettings *m_settings = nullptr;
    QTranslator *m_translator = nullptr;

    QString m_language;
    QString m_region;
    QString m_calendar;
    QString m_numberingSystem;
    QString m_decimalSeparator;
    QString m_thousandsSeparator;
    QString m_currencyCode;
    bool m_useGrouping = true;
    QString m_shortDateStyle;
    QString m_longDateStyle;
    bool m_use24HourTime = true;
    bool m_showSeconds = false;
    QString m_timeZone;
    int m_firstDayOfWeek = -1;
    QString m_weekNumbering;
    QVariantMap m_coverage;
    int m_revision = 0;
};
