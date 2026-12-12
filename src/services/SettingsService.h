#pragma once

#include <QObject>
#include <QSettings>

/**
 * Small, typed wrapper around QSettings. Only presentation preferences live
 * here; note data always belongs to SQLite.
 */
class SettingsService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool darkTheme READ darkTheme WRITE setDarkTheme NOTIFY darkThemeChanged)
    Q_PROPERTY(bool sidebarCollapsed READ sidebarCollapsed WRITE setSidebarCollapsed NOTIFY sidebarCollapsedChanged)
    Q_PROPERTY(int listViewMode READ listViewMode WRITE setListViewMode NOTIFY listViewModeChanged)
    Q_PROPERTY(int sortKey READ sortKey WRITE setSortKey NOTIFY sortKeyChanged)
    Q_PROPERTY(bool autosaveEnabled READ autosaveEnabled WRITE setAutosaveEnabled NOTIFY autosaveEnabledChanged)

public:
    explicit SettingsService(QObject *parent = nullptr);

    bool darkTheme() const;
    void setDarkTheme(bool dark);

    bool sidebarCollapsed() const;
    void setSidebarCollapsed(bool collapsed);

    int listViewMode() const;
    void setListViewMode(int mode);

    int sortKey() const;
    void setSortKey(int key);

    bool autosaveEnabled() const;
    void setAutosaveEnabled(bool enabled);

signals:
    void darkThemeChanged();
    void sidebarCollapsedChanged();
    void listViewModeChanged();
    void sortKeyChanged();
    void autosaveEnabledChanged();

private:
    mutable QSettings m_settings;
};
