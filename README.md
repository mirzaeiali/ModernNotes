# TeleNote

**TeleNote** is a local-first desktop note-taking application built with **C++17, Qt 6 and QML**.
It follows the interaction model of Samsung Notes and adapts the **Graphite** visual language of
[VibeFarsi](https://vibefarsi.ir/) to Qt Quick: neutral graphite surfaces, a warm amber accent,
soft borders, 10–14 px radii and restrained motion.

The interface is available in **26 languages** with automatic left-to-right or right-to-left layout.
Language, region, calendar, date/time format, time zone, numbering system and currency are
independent settings, so an English UI can use Persian digits, or a German UI can display Solar
Hijri dates. Notes live in a local SQLite database; there is no account, network access or cloud
dependency.

![TeleNote – dark theme](docs/screenshots/01-main-dark.png)

---

## Highlights

- **Real desktop application** – C++ backend, QML front end, CMake build, SQLite storage.
- **26 UI languages** – English by default, native language names, searchable picker, honest
  per-language coverage, English fallback and translated plural strings. Persian, Arabic, Hebrew
  and Urdu switch the layout to RTL.
- **Independent regional settings** – language, region, calendar, short/long date style, 12/24-hour
  time, seconds, time zone, first day of week, week numbering, numbering system, separators,
  grouping and currency. Every section has a live preview.
- **Nine calendar systems** – Gregorian, Solar Hijri, Islamic, Islamic Civil, Hebrew, Chinese,
  Japanese, Buddhist and Indian National. Dates are formatted for display; stored UTC timestamps
  are never rewritten.
- **Three-pane workspace** – collapsible navigation sidebar, note list/grid, distraction-free editor.
  On narrow windows the layout turns into a list + editor flow with a sidebar drawer.
- **Rich-text editing** – bold, italic, underline, strikethrough, three heading levels, bullet and
  numbered lists, left/center/right alignment, text colour, highlight, undo/redo and clear formatting.
- **Autosave** – changes are saved 850 ms after typing stops, and at least every 5 s while typing;
  the header shows saving / saved / error state. `Ctrl+S` saves immediately.
- **Complete note lifecycle** – create, edit, rename, favourite, archive, move to folder, trash,
  restore, permanently delete and empty trash.
- **Folders** – create, rename, recolour, delete (notes are kept and become “without folder”).
- **Search, sort and views** – normalised Persian/Arabic search across titles and content, sorting
  by creation/modification date, card and compact list views.
- **Themes** – Graphite dark theme by default, plus a light theme; preference is persisted.
- **Import / export** – TXT, Markdown and PDF export; TXT/Markdown import (UTF-8 and BOM aware).
- **Backup / restore** – database backup via `VACUUM INTO`, validated restore with an automatic
  pre-restore safety copy.
- **Quality-of-life details** – confirmation dialogs for destructive actions, toast notifications,
  keyboard shortcuts dialog, save status, empty states and settings page.

### Screenshots

| Editor | Light theme |
| --- | --- |
| ![Editor](docs/screenshots/02-editor.png) | ![Light](docs/screenshots/04-light-mode.png) |

| Settings | Trash |
| --- | --- |
| ![Settings](docs/screenshots/03-settings.png) | ![Trash](docs/screenshots/05-trash.png) |

The screenshots show the Persian interface (RTL). The same screens are available in
the other 25 languages, including LTR layouts.

---

## Technology

| Area | Choice |
| --- | --- |
| Language | C++17 |
| UI | Qt Quick / QML, Qt Quick Controls 2, Qt Quick Layouts |
| Storage | Qt SQL + SQLite (WAL journal, foreign keys) |
| Build | CMake 3.21+, Ninja |
| Localization | Qt Linguist (`QTranslator`, `.qm`) + generated JSON catalog |
| Calendars | ICU `udat` (Gregorian, Solar Hijri, Islamic, Hebrew, Chinese, Japanese, Buddhist, Indian National) |
| Fonts | Vazirmatn (Regular, Medium, SemiBold, Bold), SIL Open Font License; system CJK/Indic/Thai fonts for automatic script fallback |
| Tests | Qt Test |
| License | MIT |

Developed and verified with **Qt 6.12.1**, **MinGW-w64 GCC 16.2.0** (MSYS2) and **CMake 4.5.1**
on Windows 11. The code uses no web technology, React, Electron or WebView.

---

## Project structure

```text
TeleNote/
├── CMakeLists.txt
├── README.md, CONTRIBUTING.md, SECURITY.md, SUPPORT.md, CODE_OF_CONDUCT.md
├── LICENSE                     # MIT License
├── THIRD_PARTY_NOTICES.md      # Vazirmatn, Qt, ICU notices
├── .github/                    # issue forms and pull-request template
├── scripts/
│   ├── deploy.ps1              # Release build + portable deployment
│   ├── build_translations.py   # catalog → QM/TS/coverage
│   ├── render_icons.cpp        # SVG rasteriser (development utility)
│   └── render_icons.ps1        # regenerate PNG/ICO/hicolor assets
├── translations/
│   └── catalog.json            # translation source of truth (26 languages)
├── src/
│   ├── main.cpp                # startup, fonts, singletons, localization, DB bootstrap
│   ├── controllers/            # ApplicationController, NoteEditorController
│   ├── database/               # DatabaseManager + repositories (all SQL lives here)
│   ├── localization/           # LocalizationManager, CalendarFormatter
│   ├── models/                 # Note, Folder, QAbstractListModel adapters
│   ├── services/               # export, import, backup, rich text, settings
│   └── utils/                  # translated-text helper, date/text utilities
├── qml/
│   ├── Main.qml                # window, layout, shortcuts, dialogs, file pickers
│   ├── Theme.qml               # central Graphite design tokens (singleton)
│   ├── Format.qml              # localized number/date/url helpers (singleton)
│   ├── Fatal.qml               # database initialisation failure screen
│   └── components/             # sidebar, notes panel, editor, settings, dialogs
├── resources/
│   ├── fonts/                  # Vazirmatn + OFL licence
│   ├── icons/                  # SVG master + generated PNG sizes
│   ├── i18n/                   # generated QM/TS files and coverage.json
│   ├── win/                    # multi-size ICO + version resource
│   └── linux/                  # .desktop file + hicolor icons
├── tests/
│   └── test_telenote.cpp       # Qt Test suite (including localization)
└── docs/                       # screenshots, localization and architecture notes
```

QML only presents state and forwards user intents to `ApplicationController` /
`NoteEditorController`. All persistence, filtering, formatting and file work happens in C++.

---

## Build

### Prerequisites

- Qt 6.5 or newer (tested with 6.12.1), built with a C++17 compiler.
- CMake 3.21+ and Ninja.
- On Windows the tested setup is MSYS2’s `mingw64` toolchain (Qt + GCC + Ninja).

### Debug build (development)

PowerShell on the verified machine:

```powershell
$env:PATH = "C:\msys64\mingw64\bin;C:\msys64\usr\bin;$env:PATH"

cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 `
  -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe

cmake --build build --parallel 4
```

Run it while the Qt `bin` directory is on `PATH`:

```powershell
.\build\TeleNote.exe
```

### Release build

```powershell
cmake -S . -B build-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 `
  -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe `
  -DTELENOTE_BUILD_TESTS=OFF

cmake --build build-release --parallel 4
```

---

## Portable distribution (no Qt or MSYS2 needed)

A plain `TeleNote.exe` will not start on a machine without Qt because the Qt and MinGW runtime
DLLs are missing. The repository therefore contains a deployment script that collects every
required Qt DLL, QML module, SQL driver, ICU library and MinGW runtime next to the executable.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1
```

It produces:

```text
dist/TeleNote/
├── TeleNote.exe
├── README.md              # copy of this document
├── LICENSE                # MIT License
├── THIRD_PARTY_NOTICES.md
├── VAZIRMATN-OFL.txt
├── qt.conf                # points Qt at the local plugins/QML folders
├── Qt6*.dll               # Qt runtime
├── libstdc++-6.dll, libgcc_s_seh-1.dll, libwinpthread-1.dll
├── libicuuc78.dll, libicuin78.dll, libicudt78.dll
├── platforms/, sqldrivers/, imageformats/, ...
└── qml/                   # QtQuick, Controls, Layouts, Dialogs, ...
```

Copy that folder anywhere and double-click `TeleNote.exe`. The deployment was verified by launching
the app with `PATH` restricted to `C:\Windows\System32;C:\Windows` – no Qt installation visible – and
creating/editing notes successfully.

Add `-Zip` to also create `dist/TeleNote-1.0.0-win64.zip`.

---

## Run the tests

```powershell
$env:PATH = "C:\msys64\mingw64\bin;C:\msys64\usr\bin;$env:PATH"
$env:QT_QPA_PLATFORM = "offscreen"

ctest --test-dir build --output-on-failure
# or: .\build\telenote_tests.exe
```

Result on the verified build:

```text
Totals: 16 passed, 0 failed, 0 skipped, 0 blacklisted.
```

The suite covers:

- Persian digits, Jalali short/full dates, relative labels and file sizes.
- Persian text normalisation (Arabic/Persian forms, ZWNJ, diacritics) and `LIKE` escaping.
- Database creation, schema versioning/migration to v2 and backup-file validation.
- Note CRUD, search, favourites, archive, trash, permanent delete and empty trash.
- Folder CRUD, duplicate-name rejection, recolouring, note counts and safe folder deletion.
- Rich-text commands: bold, italic, underline, strike-through, headings, alignment, lists,
  text colour, highlight, clear formatting and state reporting.
- TXT/Markdown/PDF export, suggested file names, Markdown + TXT import and UTF-8/BOM round trips.
- Database backup, restore and safety behaviour.
- Language loading, English fallback, Persian/German/Arabic switching and RTL state.
- Every language paired with every calendar, with non-empty localized dates, month and weekday
  names and unchanged UTC timestamps.
- Relative-time plural forms for Arabic, Russian and Polish, plus an unresolved-placeholder check
  across all 26 languages.
- Number formatting, numbering systems, calendar switching and a check that stored UTC
  timestamps are unchanged by display settings.

### Manual UI validation performed

The real executable was driven with mouse/keyboard automation and screenshots, and the SQLite file
was inspected after each step:

- Fresh launch, empty states, dark theme, responsive three-pane layout.
- Create note (button and `Ctrl+N`), type Persian/English text, autosave and `Ctrl+S`.
- Bold/underline via `Ctrl+B` / `Ctrl+U`; formatted HTML confirmed in the database.
- Search via `Ctrl+F`, favourite toggle, archive, move to trash, restore from trash.
- Folder creation, folder navigation, light/dark theme switching and persistence.
- Settings dialog (after the layout fix shown below), save-status toast, editor overflow menu.
- Language switching between English, Persian, German and Arabic; RTL/LTR layout changes; all four
  localization sections and their live previews; calendar, numbering-system, time-zone and week
  settings; JSON/QM loading in the test suite.
- An offscreen launch matrix covering all 26 languages, each paired with a calendar and numbering
  system, completed with no Qt warnings or missing-glyph fragments. CJK, Devanagari/Bengali, Thai
  and Arabic/Persian text were inspected in rendered screenshots.

> Fix applied during validation: the settings dialog originally overflowed the 600 px window and
> its switch indicators overlapped the labels. The dialog now caps its height to the window, scrolls
> internally, and right-aligns labels in RTL.

---

## Localization and calendars

Settings are split into four sections, each with a live preview:

1. **Language** – 26 languages, native names, searchable picker, coverage percentage, English
   fallback. English is the default on first launch; the choice is persisted.
2. **Region and numbers** – region, numbering system (Western, Persian, Arabic-Indic), separators,
   grouping, currency and a formatted-number preview.
3. **Calendar** – Gregorian, Solar Hijri, Islamic, Islamic Civil, Hebrew, Chinese, Japanese,
   Buddhist and Indian National, with month/weekday names for the selected calendar.
4. **Date and time** – short/long date style, 12/24-hour clock, seconds, time zone, first day of
   week and ISO 8601/regional week numbering.

The layout direction follows the **language**, not the region or calendar. Persian, Arabic, Hebrew
and Urdu set RTL layout mirroring while leaving mixed-direction note content intact. Calendar and
time-zone changes affect formatting only: every note keeps its stored UTC timestamp.

Region names are localized through ICU (`uloc_getDisplayCountry`) using the selected UI language,
with Qt as a fallback. Vazirmatn covers Latin, Arabic and Persian; at startup TeleNote registers the
system CJK, Devanagari/Bengali and Thai fonts when present so those scripts render correctly on
Windows. No additional font data is redistributed. On a minimal Linux installation without Noto CJK
or Indic fonts, install the distribution's font packages.

Translation files are generated from `translations/catalog.json` by
`scripts/build_translations.py`. See [docs/LOCALIZATION.md](docs/LOCALIZATION.md) for the full
design, the language list and the contribution workflow.

---

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+N` | New note |
| `Ctrl+S` | Save now |
| `Ctrl+F` | Focus search |
| `Ctrl+Z` | Undo |
| `Ctrl+Shift+Z`, `Ctrl+Y` | Redo |
| `Ctrl+B` | Bold |
| `Ctrl+I` | Italic |
| `Ctrl+U` | Underline |
| `Esc` | Close the mobile editor / dialogs |

The in-app “کلیدهای میان‌بر” dialog lists the same shortcuts.

---

## Data storage

- Default database: `%APPDATA%\TeleNote\TeleNote\notes.db` (Qt `AppDataLocation`).
- Schema v2: `notes`, `folders`, `app_meta` plus indexes on modification/creation time, state and
  folder. Migrations run automatically and are transactional; the current version is stored in
  `app_meta` and `PRAGMA user_version`.
- SQLite runs with `foreign_keys=ON`, `journal_mode=WAL` and `synchronous=NORMAL`.
- Notes store both HTML and plain text, so search and previews never need to parse HTML.
- Deleting a folder keeps its notes (`ON DELETE SET NULL`).
- For isolated tests the environment variable `MN_DATABASE_PATH` overrides the database location.

---

## Implemented features

**Notes:** create, edit, autosave, manual save, rename via title, favourite, archive, move between
folders, trash, restore, delete permanently, empty trash.

**Editor:** bold, italic, underline, strikethrough, H1/H2/H3, bullet list, numbered list,
RTL/center/LTR alignment, text colour palette, highlight palette, clear formatting, undo/redo,
word/character count, localized last-modified timestamp, save-state indicator.

**Organisation:** search in titles and content, sort by last modified / created date (both
directions), card/list view, folders with colours and counts, archive/favourites/recent/trash views.

**Desktop UX:** collapsible sidebar, responsive widths, dynamic RTL/LTR layout, localized digits and
dates, nine calendars, dark/light themes, settings, confirmation dialogs, toasts, empty states,
tooltips, keyboard shortcuts.

**Files:** export TXT/Markdown/PDF, import multiple TXT/Markdown files, database backup and restore.

---

## Known limitations

- The editor intentionally focuses on the requested text formatting; it does not embed images,
  tables, drawings or checklists.
- Search is normalised `LIKE` matching, not fuzzy search or SQLite FTS; there is no result ranking.
- Notes are stored unencrypted in the local SQLite file. There is no password lock and no sync.
- Only one window is supported; notes are not draggable between folders (use the move dialog).
- Markdown support follows Qt’s Markdown reader/writer; uncommon extensions may not round-trip.
- PDF export uses `QTextDocument::print` with A4 defaults; very complex documents may paginate
  differently from the editor.
- Undo history belongs to the current editor session and is not persisted after restart.
- Qt’s own standard dialogs/menus may use English strings because Qt translation catalogs are not
  bundled (`windeployqt --no-translations`); TeleNote’s own UI is translated.
- Non-English catalogs were authored and reviewed string by string, but not by professional
  translators. Native-speaker corrections are welcome; coverage is generated from the catalog rather
  than assumed.
- Calendar rendering relies on the ICU build shipped with the deployment. The nine calendar systems
  are selectable and format through ICU, but no claim is made about every historical edge case.
- The Linux build, `.desktop` file and hicolor icons are set up in CMake but have **not** been built
  or verified on Linux by the maintainers.
- The deployed folder is ~133 MB because it contains Qt, ICU and the QML runtime. It is fully
  self-contained; trimming optional plugins (TLS, qmltooling, extra styles) is possible but not done
  by the script.

---

## Third-party licences and assets

- **Vazirmatn** font by Saber Rastikerdar and contributors, SIL Open Font License 1.1.
  The licence text is bundled at `resources/fonts/OFL.txt`.
- **Qt 6** is used under the LGPLv3/GPLv3 terms of the Qt distribution installed on the build
  machine. When redistributing the deployed folder, comply with the Qt licence that applies to your
  build (dynamic linking and licence notice requirements).
- **ICU** (International Components for Unicode) is linked for calendar formatting and is
  redistributed as part of the portable folder under the Unicode License. See the ICU distribution
  for the exact notice.
- **TeleNote application icon** – original artwork created for this project. The editable master is
  `resources/icons/telenote.svg`; PNG, ICO and Linux hicolor exports are generated from it by
  `scripts/render_icons.ps1`. No third-party icon set is used.
- **Screenshots** in `docs/screenshots/` show the application with sample notes created for testing.
- **System fonts** (Microsoft YaHei/JhengHei, Yu Gothic, Malgun Gothic, Nirmala UI,
  Leelawadee UI, Noto Sans CJK/Indic) are used at runtime when installed but are not
  redistributed with TeleNote.

The project's own source code is released under the [MIT License](LICENSE). Third-party
components keep their own licenses as described above; the MIT License does not replace
the Vazirmatn OFL, Qt, or ICU terms. The same notices are collected in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

## Contributing

Development setup, translation workflow, icon regeneration and the pull-request checklist are in
[CONTRIBUTING.md](CONTRIBUTING.md). Please also read the [Code of Conduct](CODE_OF_CONDUCT.md) and
the [Security Policy](SECURITY.md). Questions and support expectations are in
[SUPPORT.md](SUPPORT.md).

- [Architecture notes](docs/ARCHITECTURE.md)
- [Localization, region and calendar design](docs/LOCALIZATION.md)
