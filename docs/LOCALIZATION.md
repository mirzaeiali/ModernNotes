# Localization, region and calendars

ModernNotes separates four things that are often bundled together:

1. **UI language** – which translation catalog is installed.
2. **Region** – the source of regional defaults for date, number and currency.
3. **Calendar** – which calendar system formats dates.
4. **Date, time and number formats** – explicit overrides for ordering, separators,
   digits, week rules, time zone and so on.

Changing one never silently changes the others. In particular, changing the
calendar or time zone only changes **display**. Notes continue to store UTC
timestamps.

## Language

`LocalizationManager` owns the language list and installs a `QTranslator` for the
selected `.qm` file. English is the default on first launch and the fallback for
missing strings. The current language is persisted in `QSettings` and restored at
startup, before the QML engine loads.

26 languages are registered:

| Code | Language | Native name | Direction |
| --- | --- | --- | --- |
| `en` | English | English | LTR |
| `fa` | Persian | فارسی | RTL |
| `ar` | Arabic | العربية | RTL |
| `de` | German | Deutsch | LTR |
| `fr` | French | Français | LTR |
| `es` | Spanish | Español | LTR |
| `zh-CN` | Chinese (Simplified) | 简体中文 | LTR |
| `zh-TW` | Chinese (Traditional) | 繁體中文 | LTR |
| `ja` | Japanese | 日本語 | LTR |
| `ko` | Korean | 한국어 | LTR |
| `hi` | Hindi | हिन्दी | LTR |
| `ur` | Urdu | اردو | RTL |
| `tr` | Turkish | Türkçe | LTR |
| `ru` | Russian | Русский | LTR |
| `pt` | Portuguese | Português | LTR |
| `it` | Italian | Italiano | LTR |
| `nl` | Dutch | Nederlands | LTR |
| `id` | Indonesian | Bahasa Indonesia | LTR |
| `vi` | Vietnamese | Tiếng Việt | LTR |
| `th` | Thai | ไทย | LTR |
| `pl` | Polish | Polski | LTR |
| `uk` | Ukrainian | Українська | LTR |
| `sv` | Swedish | Svenska | LTR |
| `el` | Greek | Ελληνικά | LTR |
| `he` | Hebrew | עברית | RTL |
| `bn` | Bengali | বাংলা | LTR |

RTL languages set `localization.rtl`, which drives `layoutDirection`,
`LayoutMirroring` and text alignment in QML, and `QGuiApplication` layout
direction for standard dialogs. Mixed-direction note content is not reordered;
the editor keeps the text's own bidi behaviour.

## Translation catalogs

- Source file: `translations/catalog.json`.
- Generator: `scripts/build_translations.py`.
- Runtime files: `resources/i18n/modernnotes_<code>.qm`.
- Review file: `resources/i18n/modernnotes_<code>.ts`.
- Coverage report: `resources/i18n/coverage.json`.

Stable IDs are the complete English UI text. QML uses `qsTrId("...")`; C++ uses
`trText("...")` or `ModernNotes::trId("...")` from `src/utils/Translation.h`. The
generator scans these forms, writes a single-context QM catalog (the QM format
allows omitting the Contexts block when all messages share the empty context) and
regenerates the TS files.

Coverage is calculated from the catalog, not guessed. A language with missing
keys shows its real percentage in Settings and falls back to English for those
keys. Do not mark a language complete unless the catalog really contains every
key.

## Calendars

All nine requested systems are formatted through ICU's `udat` API in
`CalendarFormatter`:

- Gregorian (`gregorian`)
- Solar Hijri / Jalali (`persian`)
- Islamic (`islamic`)
- Islamic Civil (`islamic-civil`)
- Hebrew (`hebrew`)
- Chinese (`chinese`)
- Japanese (`japanese`)
- Buddhist (`buddhist`)
- Indian National (`indian`)

`CalendarFormatter` builds an ICU locale such as `en_US@calendar=persian` and uses
`udat_open`, `udat_format` and `udat_getSymbols` for dates, times, month names,
weekday names, first-day information and week numbers. Qt's `QCalendar` is not
used for these systems because several of the requested calendars are missing or
incomplete there.

If ICU is unavailable at configure time, the build fails with a clear CMake error
rather than silently dropping calendar support. The deployed portable folder
includes the ICU runtime DLLs.

## Number formatting

Number settings are independent of the language:

- numbering system: Western (`latn`), Persian (`arabext`) or Arabic-Indic (`arab`)
- decimal separator
- thousands separator
- grouping on/off
- currency code and symbol

`LocalizationManager::number`, `integer`, `percent`, `fileSize`, `currency`,
`weekNumber` and `weekNumberLabel` apply the selected settings. Digit conversion
normalises ASCII, Persian and Arabic-Indic digits before converting to the target
system, so a formatter that already produced native digits is not double-mangled.

The UI also formats counts, percentages and file sizes through `Format.qml`, which
forwards to the manager. Views must not call `Number.toLocaleString()` directly.

Region names are not stored in the translation catalog. `LocalizationManager::regions()`
and `regionName()` ask ICU's `uloc_getDisplayCountry` for the territory name in the
selected UI language, then fall back to Qt's `QLocale::territoryToString` and finally to
English. This keeps country names localized even when Qt lacks territory data for a
language.

## Fonts and script coverage

Vazirmatn is bundled and used as the primary family because it covers Latin, Arabic
and Persian well. It does not contain CJK, Devanagari, Bengali or Thai glyphs. At
startup `loadScriptFallbackFonts()` registers the relevant system fonts when they
exist and lists them as fallback families on the application font, so Qt selects a
font that actually supports the script instead of logging missing OpenType support:

- Windows: Microsoft YaHei, Microsoft JhengHei, Yu Gothic, Malgun Gothic, Nirmala UI
  and Leelawadee UI.
- macOS: PingFang, Hiragino Sans, Apple SD Gothic Neo, Devanagari Sangam MN,
  Bangla Sangam MN and Thonburi.
- Linux: the common Noto Sans CJK, Noto Sans Devanagari/Bengali/Thai and WenQuanYi
  paths.

No font data is redistributed beyond Vazirmatn; the fonts must already be installed.
A minimal Linux installation may need the distribution's Noto CJK and Indic packages.

## Date and time

Settings cover:

- short and long date style
- 12/24-hour time and optional seconds
- time zone (OS-detected on first launch)
- first day of week (regional default or explicit)
- ISO 8601 or regional week numbering

All stored timestamps are UTC ISO strings. `formatShortDate`, `formatLongDate`,
`formatTime`, `formatDateTime`, `relativeLabel` and `weekNumber` convert to the
selected time zone for display only. A regression test verifies that changing the
calendar does not change the stored epoch value.

## Adding a language

1. Add the language and native name to the registry in `LocalizationManager`.
2. Add its map to `translations/catalog.json`.
3. Add the QM file to the resource list if the build does not glob it.
4. Set `rtl` for right-to-left languages.
5. Run `python scripts/build_translations.py`.
6. Build and check Settings → Language and the preview panels in that language.

The language picker is searchable by native name and code and reports coverage
next to each incomplete language.
