// Single source of truth for the ModernNotes design system.
//
// This file is registered as the "Theme" QML singleton from main.cpp. Every
// colour, radius, spacing step, typography size and animation duration used in
// the UI is declared here so the graphite look stays consistent.
pragma Singleton
import QtQuick
import QtQml

QtObject {
    id: theme

    // Runtime appearance switch, driven by SettingsService.
    property bool dark: true

    // ------------------------------------------------------------------
    // Typography
    // ------------------------------------------------------------------
    readonly property string fontFamily: "Vazirmatn"
    readonly property int fontCaption: 11
    readonly property int fontSmall: 12
    readonly property int fontBody: 13
    readonly property int fontBodyLarge: 14
    readonly property int fontSubtitle: 16
    readonly property int fontTitle: 20
    readonly property int fontHeadline: 26
    readonly property int fontDisplay: 32

    readonly property int weightRegular: Font.Normal
    readonly property int weightMedium: Font.Medium
    readonly property int weightSemiBold: Font.DemiBold
    readonly property int weightBold: Font.Bold

    // ------------------------------------------------------------------
    // Graphite surfaces
    // ------------------------------------------------------------------
    readonly property color background: dark ? "#050506" : "#f2efe9"
    readonly property color backgroundElevated: dark ? "#080809" : "#f7f5f0"
    readonly property color card: dark ? "#09090a" : "#ffffff"
    readonly property color cardHover: dark ? "#101012" : "#fbfaf8"
    readonly property color popover: dark ? "#0d0d0e" : "#ffffff"
    readonly property color raised: dark ? "#101011" : "#f6f3ee"
    readonly property color secondary: dark ? "#161617" : "#e8e3da"
    readonly property color sidebar: dark ? "#070708" : "#ece8e1"

    // ------------------------------------------------------------------
    // Text
    // ------------------------------------------------------------------
    readonly property color text: dark ? "#f7f7f7" : "#1b1a18"
    readonly property color textSecondary: dark ? "#c6c6c9" : "#46423c"
    readonly property color textMuted: dark ? "#89898b" : "#7a746a"
    readonly property color textFaint: dark ? "#5f5f62" : "#a29b90"
    readonly property color textOnAccent: "#2e1200"

    // ------------------------------------------------------------------
    // Accent and states
    // ------------------------------------------------------------------
    readonly property color accent: dark ? "#ffa430" : "#dd8800"
    readonly property color accentHover: dark ? "#ffb65e" : "#f09a0a"
    readonly property color accentPressed: dark ? "#eb9320" : "#c77a00"
    readonly property color accentSoft: dark ? "#24ffa430" : "#1fdd8800"
    readonly property color accentFaint: dark ? "#12ffa430" : "#12dd8800"
    readonly property color destructive: dark ? "#f14d4c" : "#d13a39"
    readonly property color destructiveSoft: dark ? "#24f14d4c" : "#1fd13a39"
    readonly property color success: dark ? "#2acc8a" : "#0f9d6a"
    readonly property color successSoft: dark ? "#1f2acc8a" : "#1f0f9d6a"
    readonly property color warning: dark ? "#fab72a" : "#a96f00"

    // ------------------------------------------------------------------
    // Borders, dividers and controls
    // ------------------------------------------------------------------
    readonly property color border: dark ? "#14ffffff" : "#17000000"
    readonly property color borderStrong: dark ? "#26ffffff" : "#28000000"
    readonly property color divider: dark ? "#0fffffff" : "#12000000"
    readonly property color input: dark ? "#1cffffff" : "#12000000"
    readonly property color inputFocus: dark ? "#2bffffff" : "#20000000"
    readonly property color hover: dark ? "#0dffffff" : "#08000000"
    readonly property color pressed: dark ? "#17ffffff" : "#12000000"
    readonly property color selection: dark ? "#3dffa430" : "#33dd8800"
    readonly property color selectionText: dark ? "#fff4e6" : "#2e1200"
    readonly property color scrim: "#99000000"

    // ------------------------------------------------------------------
    // Radii, spacing and motion
    // ------------------------------------------------------------------
    readonly property int radiusSmall: 8
    readonly property int radiusMedium: 10
    readonly property int radiusLarge: 14
    readonly property int radiusXLarge: 18
    readonly property int radiusPill: 999

    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 12
    readonly property int spacingLg: 16
    readonly property int spacingXl: 24
    readonly property int spacing2xl: 32

    readonly property int durationFast: 120
    readonly property int durationBase: 200
    readonly property int durationSlow: 320

    readonly property int sidebarWidth: 244
    readonly property int sidebarRailWidth: 76
    readonly property int listWidth: 336
    readonly property int editorMaxWidth: 860

    // ------------------------------------------------------------------
    // Shared effects
    // ------------------------------------------------------------------
    readonly property color shadow: dark ? "#66000000" : "#1a000000"
    readonly property color cardShadow: dark ? "#50000000" : "#14000000"

    function alpha(colorValue, opacity) {
        return Qt.rgba(colorValue.r, colorValue.g, colorValue.b, opacity);
    }
}
