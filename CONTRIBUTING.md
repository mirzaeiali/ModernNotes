# Contributing to ModernNotes

Thank you for taking the time to improve ModernNotes. This document explains how to
set up the project, run the tests, add translations and prepare a pull request.

By participating you agree to follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Before you start

- Search existing issues and pull requests before opening a new one.
- For a large change, open an issue first so the approach can be discussed.
- Keep pull requests focused. Unrelated formatting or refactoring makes review
  harder and may be asked to move to a separate change.
- Do not add a dependency, bundled asset or code snippet unless its license is
  compatible with the MIT License and the license is documented. By submitting a
  contribution, you agree that it may be distributed under the project's MIT
  License.

## Development setup

ModernNotes is a C++17 / Qt 6 / QML application built with CMake and Ninja. The
verified environment is Windows 11 with Qt 6.12.1 and MinGW-w64 GCC 16.2.0 from
MSYS2.

```powershell
$env:PATH = "C:\msys64\mingw64\bin;C:\msys64\usr\bin;$env:PATH"

cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 `
  -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe

cmake --build build --parallel 4
```

Run the application with the Qt `bin` directory on `PATH`:

```powershell
.\build\ModernNotes.exe
```

Run the automated tests:

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
ctest --test-dir build --output-on-failure
```

Linux builds are supported by the CMake project and desktop/icon files are
installed, but the Linux build has not been verified by the maintainers yet.
Reports from Linux contributors are especially welcome.

## Code style

- Follow the style of the surrounding code; do not reformat unrelated lines.
- Keep C++ in the existing layers: QML presents state and sends intents; C++
  controllers, repositories and services own persistence and business logic.
- `QT_NO_CAST_FROM_ASCII` is enabled. Use `QStringLiteral`, `QLatin1String` or
  `QString::fromUtf8` explicitly.
- All SQL belongs in `src/database/`. Do not query the database from QML.
- All user-visible strings must be translatable (see below). Never concatenate
  translated fragments to build a sentence; use a complete string with `%1`,
  `%2` placeholders.
- Keep stored timestamps in UTC. Calendar, time zone and number settings affect
  display only and must never rewrite persisted values.
- Add or update tests for behavioural changes.

## Translations

The translation source of truth is `translations/catalog.json`. It contains the
English source strings and one map per language. Generated `.qm`, `.ts` and
`resources/i18n/coverage.json` files are build outputs; do not edit them by hand.

### Marking strings

In QML:

```qml
text: qsTrId("Save now")
```

In C++:

```cpp
showToast(QStringLiteral("success"), trText("Note saved."));
// or, when a QString is required:
const QString label = ModernNotes::trId("Note saved.");
```

Use the complete English sentence as the stable ID. Do not change an existing ID
unless the English text really changes; changing it invalidates every existing
translation for that string.

### Adding or updating a translation

1. Add the key to `translations/catalog.json` under `keys` if it is new, and add
   the translated value to each language map you can cover.
2. Keep placeholders (`%1`, `%2`) in the same order. Preserve file extensions,
   format names, acronyms and the product name.
3. For plural keys (`minute.one`, `day.other`, ...), use the category that fits
   the target language. Languages without a dual or a separate few-form may
   reuse the `other` wording. Every plural value is formatted with `%1` and the
   selected numbering system.
4. RTL languages (Arabic, Persian, Hebrew, Urdu) must use their native script.
   Do not left-to-right reorder punctuation artificially; the UI mirrors layout
   at runtime.
5. Regenerate the catalogs:

   ```powershell
   python scripts/build_translations.py
   ```

6. Rebuild and run the localization tests:

   ```powershell
   cmake --build build --parallel 4
   $env:QT_QPA_PLATFORM = "offscreen"
   ctest --test-dir build --output-on-failure
   ```

Missing translations intentionally fall back to English. Partial coverage is
reported honestly in `resources/i18n/coverage.json` and in the language picker;
do not mark a language complete unless its map really contains the keys.

## Icons and visual assets

The official artwork is the supplied raster master,
`resources/icons/modernnotes-master.jpg`. It is stored with its original bytes and
must not be redesigned, recoloured, cropped or retouched. All distributed PNG and
ICO files are generated from it with Pillow's Lanczos resampling:

```powershell
python scripts/generate_icons.py
```

The script regenerates the application PNGs, the Windows multi-size ICO and the
Linux hicolor theme files. It requires Python 3 with Pillow. Do not edit generated
PNGs or the ICO by hand, and do not add alternative artwork.

## Packaging

The release scripts are documented in the README. In short:

- `scripts/deploy.ps1` builds and stages the portable Windows folder.
- `scripts/build_installer.ps1` stages the folder and compiles the Inno Setup
  installer.
- `scripts/build_appimage.sh` builds the AppImage with linuxdeploy.
- `scripts/build_packages.sh` builds the Debian and RPM packages with CPack.

Do not commit generated installers, packages, build trees or local databases.
Release artifacts are built and published only by the tag workflow.

## Pull request checklist

- [ ] The change is focused and described clearly.
- [ ] The project builds without new warnings that were not present before.
- [ ] `ctest --test-dir build --output-on-failure` passes.
- [ ] New user-visible strings are translatable and the catalog is regenerated.
- [ ] Stored dates/timestamps are not mutated by display settings.
- [ ] New assets have a documented license and are listed in the README.
- [ ] Screenshots or a short recording are attached for visible UI changes.
- [ ] No generated build output, local database or personal settings are included.

## Commit messages

Use a short imperative subject line and explain the reason in the body when the
change is not obvious. Small, coherent commits are easier to review than one
large commit containing unrelated work.
