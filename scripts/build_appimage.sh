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
# the Qt libraries, QML imports, plugins and translations, then writes the
# AppImage to dist/. It does not publish or upload anything.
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
mkdir -p "$DIST_DIR"
(
    cd "$DIST_DIR"
    export PATH="$(dirname "$LINUXDEPLOY_PLUGIN_QT"):$PATH"
    export QML_SOURCES_PATHS="$ROOT/qml"
    export APPIMAGE_EXTRACT_AND_RUN=1
    export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"
    export QMAKE="${QMAKE:-$(command -v qmake6 || command -v qmake || true)}"
    "$LINUXDEPLOY" \
        --appdir "$APPDIR" \
        --executable "$APPDIR/usr/bin/ModernNotes" \
        --desktop-file "$APPDIR/usr/share/applications/modernnotes.desktop" \
        --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/modernnotes.png" \
        --plugin qt \
        --output appimage
)

# linuxdeploy's output name varies between versions. Normalize it to the
# versioned artifact name used by the release workflow.
shopt -s nullglob
for candidate in "$DIST_DIR"/ModernNotes*.AppImage "$DIST_DIR"/*.AppImage; do
    target="$DIST_DIR/ModernNotes-${VERSION}-x86_64.AppImage"
    if [[ "$candidate" != "$target" ]]; then
        mv -f "$candidate" "$target"
    fi
    break
done
shopt -u nullglob

if [[ ! -f "$DIST_DIR/ModernNotes-${VERSION}-x86_64.AppImage" ]]; then
    echo "error: the AppImage was not produced." >&2
    exit 1
fi

echo ""
echo "AppImage: $DIST_DIR/ModernNotes-${VERSION}-x86_64.AppImage"
