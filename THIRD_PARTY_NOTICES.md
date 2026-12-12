# Third-party notices

TeleNote itself is licensed under the MIT License; see [LICENSE](LICENSE).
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

- Components: Qt Core, Gui, Qml, Quick, Quick Controls 2, Sql, Svg
- License: the LGPLv3/GPLv3 terms of the Qt build used for the release
- Linking: dynamically linked; the Qt DLLs are shipped next to `TeleNote.exe`

When redistributing the portable folder, comply with the Qt license that applies
to the build, including dynamic-linking and notice requirements. Qt's own license
texts are available from the Qt distribution used to build the release.

## ICU

- Components: `libicuuc`, `libicuin`, `libicudt`
- License: Unicode License
- Linking: dynamically linked; the ICU DLLs are shipped next to `TeleNote.exe`

ICU is used for calendar formatting, territory display names and related locale
data. See the ICU distribution for the exact notice text.

## System fonts

Microsoft YaHei/JhengHei, Yu Gothic, Malgun Gothic, Nirmala UI, Leelawadee UI and
the Noto CJK/Indic fonts are used at runtime only when they are already installed
on the user's machine. They are not redistributed with TeleNote.

## Development-only tools

`scripts/render_icons.ps1` uses Qt SVG and Python Pillow to regenerate icons.
These tools are not part of the deployed application.
