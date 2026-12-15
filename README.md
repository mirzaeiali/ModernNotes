# ModernNotes

<p align="center">
  <img src="resources/icons/modernnotes-128.png" width="96" height="96" alt="ModernNotes application icon">
</p>

<p align="center">
  <strong>A private, local-first notebook for Windows and Linux.</strong><br>
  Rich text, folders, search, backups and calendar-aware dates — without an account or a cloud.
</p>

ModernNotes is a desktop note-taking application built with **C++17, Qt 6 and QML**.
Notes are stored in a local SQLite database, the editor is designed for writing rather
than configuration, and every regional preference is independent: an English interface
can show Solar Hijri dates and Persian digits, while a German interface can use a
different calendar, time zone and currency.

![ModernNotes with the dark theme](docs/screenshots/01-main-dark.png)

## Contents

- [Features](#features)
- [Screenshots](#screenshots)
- [Platform support](#platform-support)
- [Languages and calendars](#languages-and-calendars)
- [Installation](#installation)
- [Build from source](#build-from-source)
- [Tests and packaging](#tests-and-packaging)
- [Data, privacy and backups](#data-privacy-and-backups)
- [Keyboard shortcuts](#keyboard-shortcuts)
- [Project structure](#project-structure)
- [Roadmap and limitations](#roadmap-and-limitations)
- [Contributing](#contributing)
- [License and acknowledgements](#license-and-acknowledgements)

## Features

### Writing

- Rich-text editor with **bold**, *italic*, underline, strikethrough, three heading
  levels, bullet and numbered lists, left/center/right/justify alignment, text colour,
  highlight colour and clear formatting.
- Autosave 850 ms after typing stops and at least every 5 seconds while typing, with
  visible **saving / saved / error** state. `Ctrl+S` saves immediately.
- Word and character counts, localized last-modified time and undo/redo.
- Distraction-free editor pane; notes with unsaved changes are saved before switching.

### Organising

- **All notes, Favorites, Recent (last 7 days), Archive and Trash** views.
- Folders with colours and note counts; create, rename, recolour and delete folders
  without deleting their notes.
- Move notes between folders, mark favourites, archive, restore from trash, delete
  permanently and empty the trash.
- Search across titles and note text with normalization for Arabic/Persian letter
  variants and diacritics.
- Sort by last modified or creation date in either direction, or by title.
- Card and compact list layouts, plus a collapsible sidebar and a responsive
  list/editor flow on narrow windows.

### Files and safety

- Export a note as **TXT, Markdown or PDF**.
- Import one or more **TXT or Markdown** files as new notes, with UTF-8/BOM handling.
- Database **backup and restore** using SQLite `VACUUM INTO`; restore validates the
  source and keeps a safety copy before replacing the database.
- Confirmation dialogs for destructive actions, toast feedback, empty states and an
  in-app shortcuts reference.

### Appearance and language

- Graphite **dark theme** by default, plus a light theme; the choice is persisted.
- **26 interface languages** with native names, searchable picker and honest coverage
  reporting. Persian, Arabic, Hebrew and Urdu use right-to-left layouts.
- **Nine calendar systems** and independent date, time, number, currency and
  first-day-of-week settings, each with a live preview.
- Bundled **Vazirmatn** font for Latin, Arabic and Persian, with system-font fallback
  for CJK, Indic and Thai scripts.

## Screenshots

| Editor | Settings |
| --- | --- |
| ![Editing a note](docs/screenshots/02-editor.png) | ![Language and regional settings](docs/screenshots/03-settings.png) |

| Dark workspace | Light theme and trash |
| --- | --- |
| ![All notes](docs/screenshots/01-main-dark.png) | ![Light theme with the trash view](docs/screenshots/04-light-trash.png) |

The screenshots use sample notes created for documentation. They show the English
interface; the same screens are available in the other 25 languages.

## Platform support

### Tested

| Platform | Artifacts | Test evidence |
| --- | --- | --- |
| Windows 11 x64 | Installer and portable ZIP | Built and smoke-tested, including install, launch, database and uninstall |
| Debian 13 (trixie) x86_64 | AppImage and `.deb` | Built on a clean VM; launched headlessly and under X11; SQLite integrity checked; package installed and removed |
| Fedora 43 x86_64 | `.rpm` | Built on a clean VM; launched headlessly and under X11; SQLite integrity checked; package installed and removed |

### Supported but not tested

| Platform | Artifacts | Notes |
| --- | --- | --- |
| Windows 10 x64 | Installer and portable ZIP | Same payload as Windows 11; expected to work but not run here |
| Other glibc-compatible x86_64 Linux distributions | AppImage | Bundles Qt and QML, but inherits the Debian 13 glibc baseline; only Debian 13 was tested |

### Not supported by the prebuilt packages

- Ubuntu 24.04, Debian 12 and other releases with Qt 6.4 or older cannot install the
  `.deb` built for Debian 13: its metadata requires Qt 6.8.2, ICU 76 and libstdc++ 14.
  Use the AppImage if its glibc baseline is met, or rebuild the package on that release.
- `.rpm` packages built for Fedora 43 require Fedora 43-era Qt 6.10 and ICU 77. Other
  Fedora/RHEL releases should use the AppImage if compatible or rebuild there.
- macOS and 32-bit x86 are not official targets.

The Windows installer is per-user by default and installs under
`%LOCALAPPDATA%\Programs\ModernNotes`. It adds a Start Menu shortcut, offers an
optional desktop shortcut and includes an uninstaller. The installer also offers an
all-users mode that uses the standard Program Files location. It does not delete
notes or settings when uninstalling.

The Linux artifacts were validated on clean virtual machines: the AppImage and
`.deb` on Debian 13 and the `.rpm` on Fedora 43. Each format was installed (or
extracted), launched both headlessly and with a real X11 server, checked for a
valid SQLite database, and then removed. The AppImage was also run with no system
Qt installed. The distribution packages are intentionally distribution-dependent;
rebuild them on a similar release for the widest compatibility.

## Languages and calendars

The interface is available in:

| Language | Native name | Language | Native name |
| --- | --- | --- | --- |
| English | English | Persian | فارسی |
| Arabic | العربية | German | Deutsch |
| French | Français | Spanish | Español |
| Chinese (Simplified) | 简体中文 | Chinese (Traditional) | 繁體中文 |
| Japanese | 日本語 | Korean | 한국어 |
| Hindi | हिन्दी | Urdu | اردو |
| Turkish | Türkçe | Russian | Русский |
| Portuguese | Português | Italian | Italiano |
| Dutch | Nederlands | Indonesian | Bahasa Indonesia |
| Vietnamese | Tiếng Việt | Thai | ไทย |
| Polish | Polski | Ukrainian | Українська |
| Swedish | Svenska | Greek | Ελληνικά |
| Hebrew | עברית | Bengali | বাংলা |

All non-English catalogs cover the current string set (325 of 325 strings). They have
not been reviewed by a professional translation agency; native-speaker corrections
are welcome.

Supported calendars: **Gregorian, Solar Hijri (Persian), Islamic, Islamic Civil,
Hebrew, Chinese, Japanese, Buddhist and Indian National**. Calendar and time-zone
settings change display formatting only. Stored timestamps remain UTC and are never
rewritten by a display preference.

## Installation

Release artifacts are produced by the tag-only workflow in
[`.github/workflows/release.yml`](.github/workflows/release.yml). A release tag must
be exactly `v<version>` where `<version>` matches the CMake project version. Ordinary
commits, pull requests and manual workflow runs never publish a release. Download the
files from the [Releases page](../../releases); the examples below use version 1.0.1.

### Verify downloads

Each release includes `SHA256SUMS.txt` covering every package. Verify it before
installing. On Linux, place the packages and the checksum file in one directory:

```bash
sha256sum -c SHA256SUMS.txt
```

On Windows PowerShell, compare the reported hash with the matching line:

```powershell
Get-FileHash -Algorithm SHA256 .\ModernNotes-Setup-x64.exe
Get-Content .\SHA256SUMS.txt
```

### Windows

Both Windows packages are 64-bit and target Windows 10 or later. Windows 11 x64 was
tested; Windows 10 x64 is expected to work but was not run here.

1. Download `ModernNotes-Setup-x64.exe` from the [Releases page](../../releases).
2. Run the installer and choose an install location (per-user by default), then
   optionally enable the desktop shortcut.
3. Launch **ModernNotes** from the Start Menu or the desktop shortcut.
4. Uninstall from **Settings → Apps → Installed apps** or the Start Menu uninstall
   entry. Notes and settings remain in `%APPDATA%`.

For a portable copy, download `ModernNotes-1.0.1-win64.zip`, extract the **entire**
ZIP to a folder, then run `ModernNotes.exe` from that folder. No Qt, MinGW, MSYS2 or
ICU installation is required on the target machine. Do not launch the executable
directly from the ZIP viewer: Windows extracts only that file and the runtime DLLs
would be left behind.

### Linux

Choose the artifact for your distribution. The `.deb` and `.rpm` use the
distribution's Qt 6 runtime; the AppImage bundles Qt and QML.

```bash
# AppImage - self-contained, tested on Debian 13
chmod +x ModernNotes-1.0.1-x86_64.AppImage
./ModernNotes-1.0.1-x86_64.AppImage

# Debian 13 (trixie) - tested
sudo apt install ./ModernNotes-1.0.1-linux-amd64.deb
ModernNotes

# Fedora 43 - tested
sudo dnf install ./ModernNotes-1.0.1-linux-x86_64.rpm
ModernNotes
```

Direct AppImage execution mounts the image through FUSE and needs a
`fusermount` helper. Some minimal installations do not provide one; in that case
the launcher reports `No suitable fusermount binary found`. Run the AppImage
with its extraction fallback instead, which needs no FUSE:

```bash
./ModernNotes-1.0.1-x86_64.AppImage --appimage-extract-and-run
```

The app starts and stores notes exactly the same way in both modes.

The `.deb` requires the Qt 6.8.2, ICU 76 and libstdc++ 14 libraries from Debian 13.
It does **not** install on Ubuntu 24.04 or Debian 12, which ship Qt 6.4. Use the
AppImage if its glibc baseline is met, or rebuild the package on that release. The
`.rpm` is built for Fedora 43 and its Qt 6.10/ICU 77 runtime.

Remove a distribution package with `sudo apt remove modernnotes` or
`sudo dnf remove modernnotes`. Removing the AppImage is a matter of deleting the file.
All three formats leave the notes database in the user application-data directory.

## Build from source

Clone the repository with Git and run the commands below from the repository root.
The checkout works on Windows and Linux; the commands below select the toolchain
for each platform.

### Requirements

- C++17 compiler
- CMake 3.21 or newer and Ninja
- Qt 6.5 or newer with Core, Gui, Qml, Quick, Quick Controls 2 and Sql
- ICU (`uc` and `i18n`) for calendar formatting
- Python 3 with Pillow only if you need to regenerate the icon assets

The verified Windows environment is Qt 6.12.1 and MinGW-w64 GCC 16.2.0 from MSYS2.
Qt 6.5 is the declared minimum.

### Windows (MSYS2 / MinGW)

Install the toolchain and Qt packages:

```powershell
$env:PATH = "C:\msys64\usr\bin;$env:PATH"
pacman -S --needed `
  mingw-w64-x86_64-gcc `
  mingw-w64-x86_64-cmake `
  mingw-w64-x86_64-ninja `
  mingw-w64-x86_64-qt6-base `
  mingw-w64-x86_64-qt6-declarative `
  mingw-w64-x86_64-icu
```

`qt6-base` provides `windeployqt`. The MINGW64 repository does not publish
`mingw-w64-x86_64-qt6-tools` or `mingw-w64-x86_64-qt6-translations`, and they are not
needed: the application catalogs are generated by `scripts/build_translations.py` and
embedded in the executable.

Configure and build:

```powershell
$env:PATH = "C:\msys64\mingw64\bin;C:\msys64\usr\bin;$env:PATH"

cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 `
  -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe

cmake --build build --parallel 4
# Development only: this executable has no bundled DLLs and needs the Qt/MSYS2
# directories above on PATH. Do not distribute or double-click it from Explorer.
.\build\ModernNotes.exe
```

Qt must be on `PATH` for a plain development build. For a distributable folder, run
`scripts\deploy.ps1`; it stages every DLL, plugin and QML module and fails if a
non-system dependency is missing. `scripts\build_installer.ps1` additionally builds
the installer:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1 -Zip
powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1 -Zip
```

To verify an existing staged folder and launch it with a PATH that contains only
Windows system directories:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\verify_windows_bundle.ps1 -DistDir dist\ModernNotes
```

`scripts\test_windows_artifacts.ps1` tests the release files themselves: it extracts the
portable ZIP, verifies it, silently installs the setup into a temporary directory,
verifies the installed payload and uninstalls it again.

### Linux

Install the development packages for your distribution. The release CI uses
Debian 13 (trixie), which provides Qt 6.5 or newer:

```bash
sudo apt install build-essential cmake ninja-build \
  qt6-base-dev qt6-declarative-dev qt6-tools-dev \
  qt6-translations-l10n libicu-dev libgl1-mesa-dev
```

Ubuntu 24.04 and older Debian releases ship Qt 6.4, which is below the minimum
version; use a newer distribution, a Qt 6.5+ backport or the AppImage instead.

Then configure, build, test and optionally install:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel "$(nproc)"
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
sudo cmake --install build --prefix /usr
```

The install step places the executable, desktop entry and hicolor icons in the
standard system directories.

## Tests and packaging

### Automated tests

The Qt Test suite covers storage, migrations, note and folder lifecycles, search,
rich-text formatting, import/export, backup/restore, text encoding, localization,
calendar/number formatting and right-to-left state:

```bash
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

The suite contains 14 test functions plus the Qt Test fixture.

### Windows portable folder and installer

The release scripts need Inno Setup 6 for the installer. The Qt translation catalogs
are optional; the script uses `share/qt6/translations` when present, or accepts an
explicit path.

```powershell
# Portable folder in dist\ModernNotes, plus an optional zip
powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1 -Zip

# Installer in dist\ModernNotes-Setup-x64.exe
powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1 -Zip
```

The deployment stages `ModernNotes.exe`, Qt DLLs, QML modules, platform and SQL
plugins, ICU and MinGW runtime libraries, Qt translations, `qt.conf`, the licence
notices and the README. The installer packages that folder with a Start Menu shortcut,
optional desktop shortcut and uninstaller.

### Linux AppImage, .deb and .rpm

The AppImage script requires `linuxdeploy` and `linuxdeploy-plugin-qt`:

```bash
export LINUXDEPLOY=/path/to/linuxdeploy
export LINUXDEPLOY_PLUGIN_QT=/path/to/linuxdeploy-plugin-qt
bash scripts/build_appimage.sh
```

CPack builds both packages from the same CMake install rules. Build each format
on its target distribution, because the RPM records the builder's library
sonames (for example the ICU version):

```bash
# Debian/Ubuntu
GENERATORS=DEB bash scripts/build_packages.sh

# Fedora/RHEL
GENERATORS=RPM bash scripts/build_packages.sh
```

Artifacts are written to `dist/` and `build-linux-packages/`. Generated binaries and
packages are intentionally ignored by Git.

The shared validation script installs or extracts each artifact, launches it with
a temporary profile and database, runs a SQLite integrity check and removes the
package again (the Debian/RPM modes need root):

```bash
bash scripts/test_linux_artifacts.sh appimage
sudo bash scripts/test_linux_artifacts.sh deb
sudo bash scripts/test_linux_artifacts.sh rpm
```

### Icon regeneration

The supplied artwork is the only official application icon. The original raster master
is preserved at `resources/icons/modernnotes-master.jpg` with its exact bytes. The
Windows ICO (16, 24, 32, 48 and 256 px) and Linux hicolor PNGs (48, 64, 128, 256 and
512 px) are generated with Pillow's Lanczos resampling:

```bash
python scripts/generate_icons.py
```

The script does not crop, recolour, add effects to or redraw the master.

## Data, privacy and backups

ModernNotes has no account, telemetry, network dependency or cloud sync. Notes are
stored in a local SQLite database:

- Windows: `%APPDATA%\ModernNotes\ModernNotes\notes.db`
- Linux: `~/.local/share/ModernNotes/ModernNotes/notes.db`

The database uses WAL journaling, foreign keys and transactional schema migrations.
Notes store both rendered HTML and plain text, so search and previews do not need to
parse HTML. Deleting a folder keeps its notes and clears their folder assignment.

Existing **TeleNote 1.0** profiles are imported once at startup if no ModernNotes
profile exists. The migration copies the old data directory and settings without
deleting the originals.

Use **Settings → Database** to create a backup, or restore a validated backup. The
uninstaller removes the application files but leaves notes, settings and backups in
the user application-data directory. The database is not encrypted and has no password
lock; protect it with operating-system account security and full-disk encryption if
needed.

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
| `Esc` | Close the mobile editor or a dialog |

The in-app shortcuts dialog lists the same bindings.

## Project structure

```text
ModernNotes/
├── CMakeLists.txt              # build, install and CPack configuration
├── README.md
├── CONTRIBUTING.md, SECURITY.md, SUPPORT.md, CODE_OF_CONDUCT.md
├── LICENSE                     # MIT
├── THIRD_PARTY_NOTICES.md
├── .github/
│   ├── workflows/ci.yml        # build and test on Linux and Windows
│   ├── workflows/release.yml   # tag-only release artifacts
│   ├── RELEASE_NOTES_TEMPLATE.md
│   └── ISSUE_TEMPLATE/, PULL_REQUEST_TEMPLATE.md
├── packaging/windows/          # Inno Setup definition
├── scripts/
│   ├── deploy.ps1              # Release build + portable deployment
│   ├── build_installer.ps1     # deploy + Inno Setup
│   ├── build_appimage.sh       # AppDir + AppImage via linuxdeploy
│   ├── build_packages.sh       # CPack .deb and .rpm
│   ├── build_translations.py   # catalog → QM/TS/coverage
│   └── generate_icons.py       # master JPEG → ICO/PNG derivatives
├── translations/catalog.json   # translation source of truth
├── src/
│   ├── main.cpp                # startup, identity, fonts, database bootstrap
│   ├── controllers/            # application and editor controllers
│   ├── database/               # DatabaseManager and repositories
│   ├── localization/           # language, region, calendar and number formatting
│   ├── models/                 # Note, Folder and list models
│   ├── services/               # settings, import, export, backup, rich text
│   └── utils/
├── qml/                        # Main.qml, Theme.qml and UI components
├── resources/
│   ├── fonts/                  # Vazirmatn + OFL licence
│   ├── icons/                  # authoritative master and generated PNGs
│   ├── i18n/                   # generated QM files and coverage
│   ├── win/                    # ICO and Windows version resource
│   └── linux/                  # desktop entry and hicolor icons
├── tests/test_modernnotes.cpp  # Qt Test suite
└── docs/                       # architecture, localization notes and screenshots
```

QML presents state and forwards user intents to `ApplicationController` and
`NoteEditorController`. Persistence, filtering, formatting and file operations live in
C++ services and repositories.

## Roadmap and limitations

ModernNotes 1.0.1 is the current release. The following items are not commitments, but
they describe the known gaps:

**Next**

- Code-sign the Windows installer so SmartScreen can verify the publisher.
- Extend the Linux test matrix to Ubuntu LTS and older Fedora/RHEL releases.
- Add a reproducible Flatpak build if there is enough distribution demand.

**Under consideration**

- Optional database encryption or a password lock.
- Optional sync or export to a user-controlled folder.
- Richer editor blocks such as checklists, tables and embedded images.

**Current limitations**

- The editor does not embed images, tables, drawings or interactive checklists.
- Search is normalized `LIKE` matching, not fuzzy search or SQLite FTS; there is no
  relevance ranking.
- The database is unencrypted, there is no password lock and no built-in sync.
- Only one window is supported; notes are moved between folders with a dialog, not by
  dragging.
- Markdown support follows Qt's Markdown reader/writer; uncommon extensions may not
  round-trip perfectly.
- PDF export uses A4 defaults and may paginate very complex notes differently from the
  editor. Undo history is not persisted across restarts.
- Non-English catalogs have not been reviewed by professional translators.
- The Linux packages are distribution-dependent: the `.deb` requires Debian 13's
  Qt 6.8.2, ICU 76 and libstdc++ 14, and the `.rpm` requires Fedora 43's Qt 6.10
  and ICU 77. Neither installs on Ubuntu 24.04 or Debian 12 (Qt 6.4); use the
  AppImage if its glibc baseline is met, or rebuild the package on those releases.
- The packages are not code-signed. Windows SmartScreen and Linux package managers
  may warn about an unknown publisher.
- Linux GUI validation used offscreen and Xvfb sessions, not a physical desktop.
- The release workflow has been syntax-checked locally but has not yet run on
  GitHub Actions.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) for the development setup, code style, test
expectations and the translation workflow. Translation changes go through
`translations/catalog.json`; generated `.qm` and `.ts` files are build outputs.

Please follow the [Code of Conduct](CODE_OF_CONDUCT.md). Report security issues
privately as described in [SECURITY.md](SECURITY.md); never attach a real `notes.db` or
private note export to a public issue. Support expectations are in
[SUPPORT.md](SUPPORT.md).

## License and acknowledgements

ModernNotes source code is released under the [MIT License](LICENSE).
Copyright © 2026 Ali Mirzaei.

Third-party components keep their own licenses:

- **Qt 6** — dynamically linked Qt runtime, used under the LGPLv3/GPLv3 terms of the
  Qt build shipped with a release. The portable folder includes the corresponding Qt
  runtime libraries; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **ICU** — calendar, territory and locale formatting, Unicode License.
- **Vazirmatn** — bundled font by Saber Rastikerdar and contributors, SIL Open Font
  License 1.1; the license text is at `resources/fonts/OFL.txt`.
- **Inno Setup** — Windows installer compiler, used as a build tool.
- **linuxdeploy and AppImage** — Linux packaging tools, used as build tools.
- **System fonts** — Microsoft YaHei/JhengHei, Yu Gothic, Malgun Gothic, Nirmala UI,
  Leelawadee UI and Noto CJK/Indic fonts are used only when already installed; they are
  not redistributed.

The application icon is the supplied ModernNotes artwork. The raster master is stored
without modification; all packed sizes are generated exports of that master.
