# Regenerate every raster icon from the editable SVG master.
#
# Requires: MSYS2 MinGW Qt 6 (Qt6Svg, Qt6Gui), pkg-config, g++, Python + Pillow.
# Run from the repository root:  powershell -ExecutionPolicy Bypass -File scripts/render_icons.ps1

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$svg = Join-Path $root "resources/icons/telenote.svg"
$pngDir = Join-Path $root "resources/icons"

$env:PATH = "C:\msys64\mingw64\bin;C:\msys64\usr\bin;" + $env:PATH

$cflags = (pkg-config --cflags Qt6Svg Qt6Gui Qt6Core) -split "\s+"
$libs = (pkg-config --libs Qt6Svg Qt6Gui Qt6Core) -split "\s+"

$exe = Join-Path $env:TEMP "telenote_render_icons.exe"
& g++ -std=c++17 -O2 (Join-Path $root "scripts/render_icons.cpp") -o $exe @cflags @libs
if ($LASTEXITCODE -ne 0) { throw "Could not build the icon renderer." }

$env:QT_QPA_PLATFORM = "offscreen"
& $exe $svg $pngDir
if ($LASTEXITCODE -ne 0) { throw "Could not render the SVG." }

# Multi-size Windows icon.
python -c @"
from PIL import Image
import pathlib
root = pathlib.Path(r'$root')
src = Image.open(root / 'resources/icons/telenote-256.png').convert('RGBA')
src.save(root / 'resources/win/telenote.ico', format='ICO',
         sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
"@

# Linux hicolor theme.
foreach ($size in 48, 64, 128, 256, 512) {
    $dest = Join-Path $root "resources/linux/icons/hicolor/${size}x${size}/apps"
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    Copy-Item (Join-Path $pngDir "telenote-$size.png") (Join-Path $dest "telenote.png") -Force
}

Write-Host "Icons regenerated from $svg"
