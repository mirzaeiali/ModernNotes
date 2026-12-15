#!/usr/bin/env bash
#
# Validate the Linux release artifacts that build_appimage.sh and
# build_packages.sh produce. Run the matching mode on the distribution that
# owns the package format, as root (the Debian/RPM modes install and remove the
# package):
#
#   sudo bash scripts/test_linux_artifacts.sh appimage
#   sudo bash scripts/test_linux_artifacts.sh deb
#   sudo bash scripts/test_linux_artifacts.sh rpm
#
# The AppImage mode needs no root. Every mode checks the real payload, launches
# the application with the offscreen platform and the MN_SMOKE_TEST hook, and
# verifies that the SQLite database was created with a valid header.
#
# Fedora 43 can take close to the old 90-second limit on its first, cold start,
# especially on a virtual machine, so allow a generous margin. Override with
# SMOKE_TIMEOUT=<seconds> when debugging a slow runner.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST_DIR="${DIST_DIR:-$ROOT/dist}"
MODE="${1:-all}"
SMOKE_TIMEOUT="${SMOKE_TIMEOUT:-180}"

fail() {
    echo "error: $*" >&2
    exit 1
}

need_root() {
    if [[ "$(id -u)" -ne 0 ]]; then
        fail "this mode installs packages; run it as root or with sudo."
    fi
}

one_artifact() {
    local pattern="$1" found
    found="$(find "$DIST_DIR" -maxdepth 1 -type f -name "$pattern" -print -quit)"
    [[ -n "$found" ]] || fail "no artifact matches $DIST_DIR/$pattern"
    printf '%s\n' "$found"
}

# ---------------------------------------------------------------------------
# Shared smoke test: run the executable with a throwaway profile and database.
# ---------------------------------------------------------------------------
smoke_test() {
    local label="$1" executable="$2"
    shift 2
    local tmp status=0
    tmp="$(mktemp -d)"
    mkdir -p "$tmp/home" "$tmp/run"
    chmod 700 "$tmp/run"
    (
        HOME="$tmp/home" \
        XDG_RUNTIME_DIR="$tmp/run" \
        QT_QPA_PLATFORM=offscreen \
        MN_DATABASE_PATH="$tmp/notes.db" \
        MN_SMOKE_TEST=1 \
        timeout "$SMOKE_TIMEOUT" "$executable" "$@" >/dev/null 2>&1
    ) || status=$?
    [[ $status -eq 0 ]] ||
        fail "$label smoke test exited with status $status."
    [[ -f "$tmp/notes.db" ]] ||
        fail "$label smoke test did not create the SQLite database."
    head -c 15 "$tmp/notes.db" | grep -q '^SQLite format 3$' ||
        fail "$label created an invalid SQLite database."
    if command -v sqlite3 >/dev/null 2>&1; then
        local integrity
        integrity="$(sqlite3 "$tmp/notes.db" 'PRAGMA integrity_check;')"
        [[ "$integrity" == "ok" ]] ||
            fail "$label SQLite integrity check returned '$integrity'."
        echo "    SQLite integrity: ok"
    fi
    rm -rf "$tmp"
    echo "    $label launched and created a valid notes database"
}

check_desktop_entry() {
    local desktop_file="$1"
    [[ -f "$desktop_file" ]] || fail "missing desktop entry $desktop_file."
    grep -q '^Type=Application$' "$desktop_file" ||
        fail "the desktop entry is not an application entry."
    grep -qE '^Exec=ModernNotes([[:space:]]|$)' "$desktop_file" ||
        fail "the desktop entry does not launch ModernNotes."
    grep -q '^Icon=modernnotes$' "$desktop_file" ||
        fail "the desktop entry does not reference the official icon."
    if command -v desktop-file-validate >/dev/null 2>&1; then
        desktop-file-validate "$desktop_file" ||
            fail "desktop-file-validate rejected $desktop_file."
    fi
}

check_icons() {
    local base="$1"
    for size in 48 64 128 256 512; do
        [[ -f "$base/${size}x${size}/apps/modernnotes.png" ]] ||
            fail "missing the ${size}x${size} application icon."
    done
}

# AppImage type 2 needs /dev/fuse and a fusermount helper to mount itself. Some
# minimal images (for example Debian 13 without the fuse package) provide
# neither even though the AppImage payload is fine, so fall back to extraction.
appimage_fuse_available() {
    [[ -e /dev/fuse ]] || return 1
    command -v fusermount >/dev/null 2>&1 ||
        command -v fusermount3 >/dev/null 2>&1
}

# ---------------------------------------------------------------------------
# AppImage
# ---------------------------------------------------------------------------
test_appimage() {
    local appimage
    appimage="$(one_artifact 'ModernNotes-*-x86_64.AppImage')"
    echo "==> AppImage: $appimage"
    [[ -x "$appimage" ]] || fail "the AppImage is not executable."

    local verify_root
    verify_root="$(mktemp -d)"
    (
        cd "$verify_root"
        "$appimage" --appimage-extract >/dev/null
    )
    local appdir="$verify_root/squashfs-root"

    [[ -x "$appdir/usr/bin/ModernNotes" ]] ||
        fail "the AppImage does not contain /usr/bin/ModernNotes."
    for library in libQt6Core.so.6 libQt6Qml.so.6 libQt6Quick.so.6 \
                   libQt6Sql.so.6 libQt6QuickControls2.so.6; do
        find "$appdir" -name "$library" -print -quit | grep -q . ||
            fail "the AppImage does not bundle $library."
    done
    # Qt 6 links libpng directly into QtGui, so PNG has no imageformats plugin;
    # JPEG is the representative image plugin that linuxdeploy deploys.
    for plugin in platforms/libqxcb.so platforms/libqoffscreen.so \
                  sqldrivers/libqsqlite.so imageformats/libqjpeg.so; do
        find "$appdir" -path "*/$plugin" -print -quit | grep -q . ||
            fail "the AppImage does not bundle the $plugin plugin."
    done
    for module in QtQuick QtQml QtQuick/Controls QtQuick/Dialogs \
                  QtQuick/Layouts QtQuick/Shapes; do
        find "$appdir" -path "*/qml/$module/qmldir" -print -quit | grep -q . ||
            fail "the AppImage does not bundle the $module QML module."
    done

    check_desktop_entry "$appdir/usr/share/applications/modernnotes.desktop"
    check_icons "$appdir/usr/share/icons/hicolor"
    find "$appdir" -maxdepth 1 -name '*.desktop' -print -quit | grep -q . ||
        fail "the AppImage root has no desktop entry for desktop integration."
    find "$appdir" -maxdepth 1 -name 'modernnotes.png' -print -quit | grep -q . ||
        fail "the AppImage root has no icon for desktop integration."

    if appimage_fuse_available; then
        smoke_test "AppImage (FUSE mount)" "$appimage"
    else
        echo "    FUSE mount unavailable (/dev/fuse or fusermount missing); using --appimage-extract-and-run."
        smoke_test "AppImage (extract-and-run)" "$appimage" --appimage-extract-and-run
    fi
    rm -rf "$verify_root"
    echo "    bundled libraries, QML modules, plugins, desktop entry and icons verified"
}

# ---------------------------------------------------------------------------
# Debian package
# ---------------------------------------------------------------------------
test_deb() {
    need_root
    local deb
    deb="$(one_artifact 'ModernNotes-*-linux-amd64.deb')"
    echo "==> Debian package: $deb"

    dpkg-deb --info "$deb" >/dev/null || fail "dpkg-deb could not read the package."
    local depends
    depends="$(dpkg-deb -f "$deb" Depends)"
    for dependency in \
        qml6-module-qtcore qml6-module-qtqml qml6-module-qtqml-models \
        qml6-module-qtqml-workerscript qml6-module-qtquick \
        qml6-module-qtquick-controls qml6-module-qtquick-dialogs \
        qml6-module-qtquick-layouts qml6-module-qtquick-shapes \
        qml6-module-qtquick-templates qml6-module-qtquick-window \
        libqt6sql6-sqlite qt6-qpa-plugins; do
        grep -q "$dependency" <<<"$depends" ||
            fail "the .deb does not depend on $dependency."
    done
    echo "    Depends: $depends"

    local contents
    contents="$(dpkg-deb -c "$deb")"
    grep -q '\./usr/bin/ModernNotes$' <<<"$contents" ||
        fail "the .deb does not install /usr/bin/ModernNotes."
    grep -q '\./usr/share/applications/modernnotes.desktop$' <<<"$contents" ||
        fail "the .deb does not install the desktop entry."
    grep -q '\./usr/share/icons/hicolor/512x512/apps/modernnotes.png$' <<<"$contents" ||
        fail "the .deb does not install the official icon."

    apt-get install -y "$deb"
    dpkg-query -W -f='${Status}\n' modernnotes | grep -q 'install ok installed' ||
        fail "the .deb did not install."

    check_desktop_entry /usr/share/applications/modernnotes.desktop
    check_icons /usr/share/icons/hicolor
    smoke_test "installed .deb" /usr/bin/ModernNotes

    apt-get remove -y modernnotes
    [[ ! -e /usr/bin/ModernNotes ]] ||
        fail "removing the .deb left /usr/bin/ModernNotes behind."
    echo "    install, launch, database and uninstall verified"
}

# ---------------------------------------------------------------------------
# RPM package
# ---------------------------------------------------------------------------
test_rpm() {
    need_root
    local rpm
    rpm="$(one_artifact 'ModernNotes-*-linux-x86_64.rpm')"
    echo "==> RPM package: $rpm"

    rpm -qip "$rpm" >/dev/null || fail "rpm could not read the package."
    local requires
    requires="$(rpm -qpR "$rpm")"
    for dependency in qt6-qtbase qt6-qtbase-gui qt6-qtdeclarative; do
        grep -q "^${dependency}" <<<"$requires" ||
            fail "the .rpm does not require $dependency."
    done
    echo "    Requires: $(tr '\n' ' ' <<<"$requires")"

    rpm -qlp "$rpm" | grep -q '^/usr/bin/ModernNotes$' ||
        fail "the .rpm does not install /usr/bin/ModernNotes."
    rpm -qlp "$rpm" | grep -q '^/usr/share/applications/modernnotes.desktop$' ||
        fail "the .rpm does not install the desktop entry."
    rpm -qlp "$rpm" | grep -q '^/usr/share/icons/hicolor/512x512/apps/modernnotes.png$' ||
        fail "the .rpm does not install the official icon."

    if command -v dnf >/dev/null 2>&1; then
        dnf install -y "$rpm"
    else
        rpm -Uvh --replacepkgs "$rpm"
    fi
    rpm -q modernnotes >/dev/null || fail "the .rpm did not install."

    check_desktop_entry /usr/share/applications/modernnotes.desktop
    check_icons /usr/share/icons/hicolor
    smoke_test "installed .rpm" /usr/bin/ModernNotes

    if command -v dnf >/dev/null 2>&1; then
        dnf remove -y modernnotes
    else
        rpm -e modernnotes
    fi
    [[ ! -e /usr/bin/ModernNotes ]] ||
        fail "removing the .rpm left /usr/bin/ModernNotes behind."
    echo "    install, launch, database and uninstall verified"
}

case "$MODE" in
    appimage) test_appimage ;;
    deb) test_deb ;;
    rpm) test_rpm ;;
    all)
        test_appimage
        test_deb
        test_rpm
        ;;
    *)
        fail "unknown mode '$MODE' (expected appimage, deb, rpm or all)."
        ;;
esac

echo ""
echo "All requested Linux artifact checks passed."
