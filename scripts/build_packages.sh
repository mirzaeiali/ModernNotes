#!/usr/bin/env bash
#
# Build Debian and RPM packages with CPack.
#
# The generated packages use the distribution's Qt 6 packages as dependencies;
# they are not self-contained like the AppImage. Run this on the oldest Linux
# distribution you intend to support so the recorded dependencies match it.
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build-linux-packages}"
GENERATORS="${GENERATORS:-DEB;RPM}"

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

echo ""
echo "Packages were written to $BUILD_DIR"
find "$BUILD_DIR" -maxdepth 1 -type f \( -name '*.deb' -o -name '*.rpm' \) -print
