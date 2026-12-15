#!/usr/bin/env bash
#
# Build Debian and RPM packages with CPack.
#
# The generated packages use the distribution's Qt 6 packages as dependencies;
# they are not self-contained like the AppImage. Run this on the oldest Linux
# distribution you intend to support so the recorded dependencies match it.
#
# The resulting files are copied to dist/ with stable release names:
#   ModernNotes-<version>-linux-amd64.deb
#   ModernNotes-<version>-linux-x86_64.rpm
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-linux-packages}"
DIST_DIR="$ROOT/dist"
GENERATORS="${GENERATORS:-DEB;RPM}"

VERSION="$(sed -n 's/^project(ModernNotes VERSION \([0-9][0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
if [[ -z "$VERSION" ]]; then
    echo "error: could not read the project version from CMakeLists.txt." >&2
    exit 1
fi

mkdir -p "$DIST_DIR"
rm -f "$BUILD_DIR"/*.deb "$BUILD_DIR"/*.rpm

echo "==> Configuring the Linux release build"
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DMODERNNOTES_BUILD_TESTS=OFF

echo "==> Building"
cmake --build "$BUILD_DIR" --parallel "${JOBS:-$(nproc)}"

echo "==> Packaging with CPack ($GENERATORS)"
(
    cd "$BUILD_DIR"
    cpack -G "$GENERATORS"
)

fail() {
    echo "error: $*" >&2
    exit 1
}

# ---------------------------------------------------------------------------
# Debian package
# ---------------------------------------------------------------------------
if [[ "$GENERATORS" == *DEB* ]]; then
    deb_source="$(find "$BUILD_DIR" -maxdepth 1 -type f -name '*.deb' -print -quit)"
    [[ -n "$deb_source" ]] || fail "CPack did not produce a .deb file."
    deb_target="$DIST_DIR/ModernNotes-${VERSION}-linux-amd64.deb"
    cp -f "$deb_source" "$deb_target"

    command -v dpkg-deb >/dev/null || fail "dpkg-deb is required to validate the Debian package."
    echo "==> Validating $deb_target"
    dpkg-deb --info "$deb_target" >/dev/null

    deb_depends="$(dpkg-deb -f "$deb_target" Depends)"
    for dependency in \
        qml6-module-qtcore \
        qml6-module-qtqml \
        qml6-module-qtqml-models \
        qml6-module-qtqml-workerscript \
        qml6-module-qtquick \
        qml6-module-qtquick-controls \
        qml6-module-qtquick-dialogs \
        qml6-module-qtquick-layouts \
        qml6-module-qtquick-shapes \
        qml6-module-qtquick-templates \
        qml6-module-qtquick-window \
        qml6-module-qt-labs-folderlistmodel \
        libqt6sql6-sqlite \
        qt6-qpa-plugins; do
        grep -q "$dependency" <<<"$deb_depends" ||
            fail "the .deb does not declare the runtime dependency $dependency."
    done

    deb_contents="$(dpkg-deb -c "$deb_target")"
    grep -q '\./usr/bin/ModernNotes$' <<<"$deb_contents" ||
        fail "the .deb does not install /usr/bin/ModernNotes."
    grep -q '\./usr/share/applications/modernnotes.desktop$' <<<"$deb_contents" ||
        fail "the .deb does not install the desktop entry."
    grep -q '\./usr/share/icons/hicolor/256x256/apps/modernnotes.png$' <<<"$deb_contents" ||
        fail "the .deb does not install the official icon."

    echo "    Depends: $deb_depends"
fi

# ---------------------------------------------------------------------------
# RPM package
# ---------------------------------------------------------------------------
if [[ "$GENERATORS" == *RPM* ]]; then
    rpm_source="$(find "$BUILD_DIR" -maxdepth 1 -type f -name '*.rpm' -print -quit)"
    [[ -n "$rpm_source" ]] || fail "CPack did not produce an .rpm file."
    rpm_target="$DIST_DIR/ModernNotes-${VERSION}-linux-x86_64.rpm"
    cp -f "$rpm_source" "$rpm_target"

    command -v rpm >/dev/null || fail "rpm is required to validate the RPM package."
    echo "==> Validating $rpm_target"
    rpm -qip "$rpm_target" >/dev/null

    rpm_requires="$(rpm -qpR "$rpm_target")"
    # Fedora keeps the QML modules in qt6-qtdeclarative and the SQLite driver in
    # qt6-qtbase; qt6-qtquickcontrols2 and qt6-qtbase-sqlite do not exist there.
    for dependency in qt6-qtbase qt6-qtbase-gui qt6-qtdeclarative; do
        grep -q "^${dependency}" <<<"$rpm_requires" ||
            fail "the .rpm does not declare the runtime dependency $dependency."
    done

    rpm_contents="$(rpm -qlp "$rpm_target")"
    grep -q '^/usr/bin/ModernNotes$' <<<"$rpm_contents" ||
        fail "the .rpm does not install /usr/bin/ModernNotes."
    grep -q '^/usr/share/applications/modernnotes.desktop$' <<<"$rpm_contents" ||
        fail "the .rpm does not install the desktop entry."
    grep -q '^/usr/share/icons/hicolor/256x256/apps/modernnotes.png$' <<<"$rpm_contents" ||
        fail "the .rpm does not install the official icon."

    echo "    Requires: $rpm_requires"
fi

echo ""
echo "Packages were written to $DIST_DIR"
for artifact in "$DIST_DIR"/ModernNotes-"$VERSION"-linux-*.deb \
                "$DIST_DIR"/ModernNotes-"$VERSION"-linux-*.rpm; do
    [[ -f "$artifact" ]] || continue
    size="$(du -h "$artifact" | cut -f1)"
    checksum="$(sha256sum "$artifact" | cut -d' ' -f1)"
    echo "    $(basename "$artifact")  $size  sha256=$checksum"
done
