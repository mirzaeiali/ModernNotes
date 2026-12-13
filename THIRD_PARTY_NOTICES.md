# Third-party notices

ModernNotes itself is licensed under the MIT License; see [LICENSE](LICENSE).
The components below keep their own licenses.

## Vazirmatn font

- Files: `resources/fonts/Vazirmatn-*.ttf`
- Copyright: Saber Rastikerdar and contributors
- License: SIL Open Font License 1.1
- License text: `resources/fonts/OFL.txt` (also copied to the portable folder as
  `VAZIRMATN-OFL.txt`)

The font is embedded in the application resources and is redistributed under the
terms of the SIL Open Font License. It is not sold on its own.

## Qt 6

- Components: Qt Core, Gui, Qml, Quick, Quick Controls 2, Sql
- License: the LGPLv3/GPLv3 terms of the Qt build used for the release
- Linking: dynamically linked; the Qt DLLs, QML modules, plugins and optional Qt
  translation catalogs are shipped next to `ModernNotes.exe`

When redistributing the portable folder, comply with the Qt license that applies
to the build, including dynamic-linking and notice requirements. The Qt license
texts from the build are included in the portable folder under `licenses/`; the
same directory contains the license texts for the MinGW runtime and other
redistributed libraries.

## ICU

- Components: `libicuuc`, `libicuin`, `libicudt`
- License: Unicode License
- Linking: dynamically linked; the ICU DLLs are shipped next to `ModernNotes.exe`

ICU is used for calendar formatting, territory display names and related locale
data. The ICU license text is included in the portable folder under
`licenses/icu/`.

## System fonts

Microsoft YaHei/JhengHei, Yu Gothic, Malgun Gothic, Nirmala UI, Leelawadee UI and
the Noto CJK/Indic fonts are used at runtime only when they are already installed
on the user's machine. They are not redistributed with ModernNotes.

## Development-only tools

The icon derivatives are generated with Python Pillow by
`scripts/generate_icons.py`. The Windows installer is compiled with Inno Setup.
Linux AppImages are assembled with linuxdeploy and linuxdeploy-plugin-qt, and the
Debian/RPM packages are produced with CMake's CPack. Translation catalogs are
compiled with Qt's `lrelease`. None of these build tools are part of the deployed
application.
