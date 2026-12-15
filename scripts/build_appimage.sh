#!/usr/bin/env bash
#
# Build a self-contained ModernNotes AppImage.
#
# Requirements:
#   - CMake, Ninja, a C++17 compiler and Qt 6.5+ development packages
#   - linuxdeploy and linuxdeploy-plugin-qt available in PATH, or passed via
#     LINUXDEPLOY and LINUXDEPLOY_PLUGIN_QT
#
# The script installs the application into an AppDir, lets linuxdeploy collect
# the Qt libraries, QML imports, plugins and translations, then verifies the
# produced AppImage and writes it to dist/. It does not publish or upload
# anything.
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-linux-appimage}"
APPDIR="${APPDIR:-$ROOT/dist/ModernNotes.AppDir}"
DIST_DIR="$ROOT/dist"
LINUXDEPLOY="${LINUXDEPLOY:-$(command -v linuxdeploy || true)}"
LINUXDEPLOY_PLUGIN_QT="${LINUXDEPLOY_PLUGIN_QT:-$(command -v linuxdeploy-plugin-qt || true)}"

if [[ -z "$LINUXDEPLOY" ]]; then
    echo "error: linuxdeploy was not found." >&2
    echo "Install it or set LINUXDEPLOY=/path/to/linuxdeploy." >&2
    exit 1
fi
if [[ -z "$LINUXDEPLOY_PLUGIN_QT" ]]; then
    echo "error: linuxdeploy-plugin-qt was not found." >&2
    echo "Install it or set LINUXDEPLOY_PLUGIN_QT=/path/to/linuxdeploy-plugin-qt." >&2
    exit 1
fi

VERSION="$(sed -n 's/^project(ModernNotes VERSION \([0-9][0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
if [[ -z "$VERSION" ]]; then
    echo "error: could not read the project version from CMakeLists.txt." >&2
    exit 1
fi
if [[ "$(uname -m)" != "x86_64" ]]; then
    echo "error: this release script builds the x86_64 AppImage; host is $(uname -m)." >&2
    exit 1
fi

TARGET="$DIST_DIR/ModernNotes-${VERSION}-x86_64.AppImage"
mkdir -p "$DIST_DIR"
rm -f "$TARGET" "$DIST_DIR"/ModernNotes-*.AppImage

echo "==> Configuring the Linux release build"
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DMODERNNOTES_BUILD_TESTS=OFF

echo "==> Building"
cmake --build "$BUILD_DIR" --parallel "${JOBS:-$(nproc)}"

echo "==> Staging AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$BUILD_DIR"

if [[ ! -x "$APPDIR/usr/bin/ModernNotes" ]]; then
    echo "error: the installed executable was not found in the AppDir." >&2
    exit 1
fi

# linuxdeploy needs a desktop file and an icon at the AppDir root. CMake already
# installed both under usr/share, so use those copies as the source of truth.
echo "==> Collecting Qt runtime and QML modules"
if [[ -z "${QMAKE:-}" ]]; then
    if command -v qmake6 >/dev/null 2>&1; then
        QMAKE="$(command -v qmake6)"
    elif [[ -x /usr/lib/qt6/bin/qmake6 ]]; then
        QMAKE=/usr/lib/qt6/bin/qmake6
    elif command -v qmake >/dev/null 2>&1; then
        QMAKE="$(command -v qmake)"
    fi
fi
if [[ -z "${QMAKE:-}" ]]; then
    echo "error: qmake6 was not found; install qt6-base-dev-tools." >&2
    exit 1
fi
export QMAKE

(
    cd "$DIST_DIR"
    export PATH="$(dirname "$LINUXDEPLOY_PLUGIN_QT"):$PATH"
    export QML_SOURCES_PATHS="$ROOT/qml"
    export APPIMAGE_EXTRACT_AND_RUN=1
    export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"
    "$LINUXDEPLOY" \
        --appdir "$APPDIR" \
        --executable "$APPDIR/usr/bin/ModernNotes" \
        --desktop-file "$APPDIR/usr/share/applications/modernnotes.desktop" \
        --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/modernnotes.png" \
        --plugin qt
)

# linuxdeploy only copies platform plugins the executable links against, so the
# offscreen plugin is absent. It is tiny, harmless on a desktop, and lets the
# self-contained AppImage run headless for the smoke test.
offscreen_plugin="$APPDIR/usr/plugins/platforms/libqoffscreen.so"
if [[ ! -f "$offscreen_plugin" ]]; then
    qt_plugins="$("$QMAKE" -query QT_INSTALL_PLUGINS)"
    if [[ -f "$qt_plugins/platforms/libqoffscreen.so" ]]; then
        mkdir -p "$(dirname "$offscreen_plugin")"
        cp -f "$qt_plugins/platforms/libqoffscreen.so" "$offscreen_plugin"
    fi
fi

(
    cd "$DIST_DIR"
    export APPIMAGE_EXTRACT_AND_RUN=1
    export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"
    "$LINUXDEPLOY" --appdir "$APPDIR" --output appimage
)

# linuxdeploy's output name varies between versions. Normalize it to the
# versioned artifact name used by the release workflow.
shopt -s nullglob
for candidate in "$DIST_DIR"/ModernNotes*.AppImage "$DIST_DIR"/*.AppImage; do
    if [[ "$candidate" != "$TARGET" ]]; then
        mv -f "$candidate" "$TARGET"
    fi
    break
done
shopt -u nullglob

if [[ ! -f "$TARGET" ]]; then
    echo "error: the AppImage was not produced." >&2
    exit 1
fi
chmod +x "$TARGET"

# ---------------------------------------------------------------------------
# Verify the actual AppImage contents, not just that a file was produced.
# ---------------------------------------------------------------------------
echo "==> Verifying the AppImage contents"
verify_root="$(mktemp -d)"
runtime_root="$(mktemp -d)"
cleanup() {
    rm -rf "$verify_root" "$runtime_root"
}
trap cleanup EXIT

(
    cd "$verify_root"
    "$TARGET" --appimage-extract >/dev/null
)
appdir="$verify_root/squashfs-root"

fail() {
    echo "error: $*" >&2
    exit 1
}

[[ -x "$appdir/usr/bin/ModernNotes" ]] ||
    fail "the AppImage does not contain /usr/bin/ModernNotes."

for library in libQt6Core.so.6 libQt6Qml.so.6 libQt6Quick.so.6 libQt6Sql.so.6; do
    path="$(find "$appdir" -name "$library" -print -quit)"
    [[ -n "$path" ]] || fail "the AppImage does not bundle $library."
done

for plugin in platforms/libqxcb.so platforms/libqoffscreen.so \
              sqldrivers/libqsqlite.so imageformats/libqjpeg.so; do
    path="$(find "$appdir" -path "*/$plugin" -print -quit)"
    [[ -n "$path" ]] || fail "the AppImage does not bundle the $plugin plugin."
done

for module in QtQuick QtQml QtQuick/Controls QtQuick/Dialogs QtQuick/Layouts QtQuick/Shapes; do
    path="$(find "$appdir" -path "*/qml/$module/qmldir" -print -quit)"
    [[ -n "$path" ]] || fail "the AppImage does not bundle the $module QML module."
done

desktop_file="$(find "$appdir" -name modernnotes.desktop -print -quit)"
[[ -n "$desktop_file" ]] || fail "the AppImage does not contain the desktop entry."
icon_file="$(find "$appdir" -name modernnotes.png -print -quit)"
[[ -n "$icon_file" ]] || fail "the AppImage does not contain the official icon."

grep -qE '^Exec=ModernNotes([[:space:]]|$)' "$desktop_file" ||
    fail "the AppImage desktop entry does not launch ModernNotes."
grep -q '^Icon=modernnotes$' "$desktop_file" ||
    fail "the AppImage desktop entry does not reference the official icon."

# Run the AppImage's bundled runtime and QML tree without a display. This uses
# the same smoke-test hook as the Windows deployment validation.
echo "==> Launching the AppImage with a temporary database"
mkdir -p "$runtime_root/home" "$runtime_root/run"
chmod 700 "$runtime_root/run"
set +e
HOME="$runtime_root/home" \
XDG_RUNTIME_DIR="$runtime_root/run" \
APPIMAGE_EXTRACT_AND_RUN=1 \
QT_QPA_PLATFORM=offscreen \
MN_DATABASE_PATH="$runtime_root/notes.db" \
MN_SMOKE_TEST=1 \
timeout 90 "$TARGET" --appimage-extract-and-run >/dev/null 2>&1
smoke_status=$?
set -e
[[ $smoke_status -eq 0 ]] ||
    fail "the AppImage smoke test failed with exit code $smoke_status."
[[ -f "$runtime_root/notes.db" ]] ||
    fail "the AppImage smoke test did not create the SQLite database."
head -c 15 "$runtime_root/notes.db" | grep -q '^SQLite format 3$' ||
    fail "the AppImage smoke test created an invalid SQLite database."

size="$(du -h "$TARGET" | cut -f1)"
checksum="$(sha256sum "$TARGET" | cut -d' ' -f1)"
echo ""
echo "AppImage: $TARGET"
echo "Size:     $size"
echo "SHA-256:  $checksum"
