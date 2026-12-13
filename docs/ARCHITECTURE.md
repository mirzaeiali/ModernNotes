# Architecture

ModernNotes is a C++17 desktop application with a Qt Quick/QML front end. The code is
deliberately layered so that QML contains presentation logic only.

## Layers

```text
QML views
  Main.qml, SettingsPanel.qml, components/*
        │  properties, signals, Q_INVOKABLE calls
        ▼
Controllers
  ApplicationController, NoteEditorController
        │
        ├──────────────► LocalizationManager ──► CalendarFormatter (ICU)
        ├──────────────► ExportService / ImportService / BackupService
        └──────────────► Repositories
                              │
                              ▼
                         DatabaseManager
                         Qt SQL + SQLite
```

### `src/main.cpp`

- Sets application identity and version.
- Creates `LocalizationManager` **before** the database and QML engine so the
  saved language and direction are applied at startup.
- Loads fonts, registers QML singletons (`Theme`, `Format`), creates the QML
  engine and context properties (`app`, `localization`).
- Opens the database (or shows the fatal-error screen) and starts the event loop.

### Controllers

`ApplicationController` is the application-level facade exposed to QML as `app`.
It owns the current view, search query, sort order, note selection, counts,
toasts, folder operations, trash operations, import/export dialogs and settings
that are not language-related (theme, view mode, autosave). It forwards note
editing to `NoteEditorController`.

`NoteEditorController` owns the rich-text document, formatting state, save state,
autosave timer, word/character counts and the conversion between the editor
document and the stored HTML/plain-text pair. It receives `LocalizationManager*`
so date and size labels use the same settings as the rest of the UI.

### Models

`NoteListModel` and `FolderListModel` are `QAbstractListModel` adapters over data
returned by repositories. They expose display-ready roles (relative date, size,
counts) but do not query SQL themselves.

### Database

`DatabaseManager` opens the SQLite file, enables `foreign_keys`, WAL and
`synchronous=NORMAL`, and runs transactional migrations. The schema is versioned
both in `PRAGMA user_version` and in the `app_meta` table.

Repositories (`NoteRepository`, `FolderRepository`) contain all SQL. They accept
and return `Note` / `Folder` values and use UTC ISO timestamps. Folder deletion
uses `ON DELETE SET NULL`, so notes are kept and become “without folder”.

### Services

- `ExportService` writes TXT, Markdown and PDF.
- `ImportService` reads TXT/Markdown with UTF-8/BOM handling.
- `BackupService` creates a backup with `VACUUM INTO`, validates a selected
  backup, keeps a safety copy and restores transactionally.
- `RichTextFormatter` applies editor commands and reports formatting state.
- `TextUtils` normalises Persian/Arabic characters for search and produces
  escaped `LIKE` patterns.

### Localization

`LocalizationManager` is the single source of truth for language, region,
calendar, number, date/time, time-zone, week and currency settings. It installs
the translator, exposes settings and formatting functions to QML, and reports
catalog coverage. `CalendarFormatter` isolates ICU calendar/date work so the
translation layer does not depend on calendar internals.

See [LOCALIZATION.md](LOCALIZATION.md) for details.

## Data flow for a note edit

1. The user types in `EditorPane.qml`.
2. QML calls `NoteEditorController` formatting/save methods or updates its
   document.
3. The controller converts the document to HTML + plain text.
4. `ApplicationController` asks `NoteRepository` to update the row.
5. The repository writes a UTC timestamp.
6. `NoteListModel` refreshes, and views format dates through
   `LocalizationManager`.

Display formatting never writes back to the database.

## Threading

All database, file and formatting work currently runs on the GUI thread. The
operations are short (local SQLite, small text files). If a long-running import or
export is added, it should move to a worker and report progress through signals
rather than blocking the event loop.

## Error handling

- Database open/migration failures show `Fatal.qml` with a translated message.
- Recoverable operations return a bool plus an error string or emit a toast.
- User-visible errors are translated with `trText` / `qsTrId`; technical context
  is preserved with `%1` placeholders.
- Destructive actions require confirmation and, where relevant, a safety copy.

## Build and resources

CMake globs QML files with `CONFIGURE_DEPENDS`, compiles the Qt resources, links
Qt Core/Gui/Quick/QuickControls/Sql and ICU (`icuuc`, `icui18n`). On Windows a
`.rc` file embeds the multi-size icon and version metadata. On Linux the build
installs a `.desktop` file and hicolor icons, but the Linux build is not verified
on the current development machine. Both platforms use the same supplied raster
artwork, resized into the platform icon formats by `scripts/generate_icons.py`.

At startup `main.cpp` registers the bundled Vazirmatn fonts and, when available,
the system CJK, Devanagari/Bengali and Thai fonts, then applies the whole list as
fallback families on the application font. This explicit fallback is needed
because Vazirmatn has no glyphs for those scripts and Qt's automatic fallback was
incomplete with the MinGW Qt build used for the portable release.
