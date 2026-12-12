#include "services/SettingsService.h"

SettingsService::SettingsService(QObject *parent)
    : QObject(parent)
    , m_settings()
{
}

bool SettingsService::darkTheme() const
{
    return m_settings.value(QStringLiteral("appearance/darkTheme"), true).toBool();
}

void SettingsService::setDarkTheme(bool dark)
{
    if (darkTheme() == dark)
        return;
    m_settings.setValue(QStringLiteral("appearance/darkTheme"), dark);
    emit darkThemeChanged();
}

bool SettingsService::sidebarCollapsed() const
{
    return m_settings.value(QStringLiteral("layout/sidebarCollapsed"), false).toBool();
}

void SettingsService::setSidebarCollapsed(bool collapsed)
{
    if (sidebarCollapsed() == collapsed)
        return;
    m_settings.setValue(QStringLiteral("layout/sidebarCollapsed"), collapsed);
    emit sidebarCollapsedChanged();
}

int SettingsService::listViewMode() const
{
    return qBound(0, m_settings.value(QStringLiteral("layout/listViewMode"), 0).toInt(), 1);
}

void SettingsService::setListViewMode(int mode)
{
    const int bounded = qBound(0, mode, 1);
    if (listViewMode() == bounded)
        return;
    m_settings.setValue(QStringLiteral("layout/listViewMode"), bounded);
    emit listViewModeChanged();
}

int SettingsService::sortKey() const
{
    return qBound(0, m_settings.value(QStringLiteral("notes/sortKey"), 0).toInt(), 4);
}

void SettingsService::setSortKey(int key)
{
    const int bounded = qBound(0, key, 4);
    if (sortKey() == bounded)
        return;
    m_settings.setValue(QStringLiteral("notes/sortKey"), bounded);
    emit sortKeyChanged();
}

bool SettingsService::autosaveEnabled() const
{
    return m_settings.value(QStringLiteral("editor/autosave"), true).toBool();
}

void SettingsService::setAutosaveEnabled(bool enabled)
{
    if (autosaveEnabled() == enabled)
        return;
    m_settings.setValue(QStringLiteral("editor/autosave"), enabled);
    emit autosaveEnabledChanged();
}
