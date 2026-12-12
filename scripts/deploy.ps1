<#
.SYNOPSIS
    Builds TeleNote in Release mode and produces a self-contained folder that
    runs on Windows machines without Qt or MSYS2 installed.

.DESCRIPTION
    Requires Qt 6 (MinGW build) and CMake. By default the script expects the
    MSYS2 toolchain at C:\msys64\mingw64 and CMake on PATH (or CMake installed
    through the Python launcher, as on the development machine).

    Output: dist\TeleNote\TeleNote.exe together with every Qt DLL, QML module
    and compiler runtime it needs. The folder can be copied anywhere.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1
#>
param(
    [string]$QtRoot = "C:\msys64\mingw64",
    [string]$BuildDir = "",
    [string]$DistDir = "",
    [switch]$Zip
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDir) { $BuildDir = Join-Path $root "build-release" }
if (-not $DistDir) { $DistDir = Join-Path $root "dist\TeleNote" }

$qtBin = Join-Path $QtRoot "bin"
if (-not (Test-Path (Join-Path $qtBin "windeployqt.exe"))) {
    throw "windeployqt.exe not found under $qtBin. Pass -QtRoot <path-to-qt>."
}

# Make sure the MinGW runtime and Qt tools are reachable while building.
$env:PATH = "$qtBin;C:\msys64\usr\bin;$env:PATH"

function Find-CMake {
    $candidates = @(
        "$env:APPDATA\Python\Python314\Scripts\cmake.exe",
        "C:\msys64\mingw64\bin\cmake.exe",
        "cmake"
    )
    foreach ($candidate in $candidates) {
        $command = Get-Command $candidate -ErrorAction SilentlyContinue
        if ($command) { return $command.Source }
    }
    throw "CMake was not found. Install CMake and add it to PATH."
}

$cmake = Find-CMake

Write-Host "==> Configuring Release build" -ForegroundColor Cyan
& $cmake -S $root -B $BuildDir -G Ninja `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_PREFIX_PATH="$($QtRoot.Replace('\','/'))" `
    -DCMAKE_CXX_COMPILER="$($qtBin.Replace('\','/'))/g++.exe" `
    -DTELENOTE_BUILD_TESTS=OFF
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }

Write-Host "==> Building" -ForegroundColor Cyan
& $cmake --build $BuildDir --parallel 4
if ($LASTEXITCODE -ne 0) { throw "Build failed." }

Write-Host "==> Collecting runtime files" -ForegroundColor Cyan
if (Test-Path $DistDir) { Remove-Item $DistDir -Recurse -Force }
New-Item -ItemType Directory -Path $DistDir -Force | Out-Null
Copy-Item (Join-Path $BuildDir "TeleNote.exe") $DistDir

& (Join-Path $qtBin "windeployqt.exe") `
    --release `
    --compiler-runtime `
    --no-translations `
    --qmldir (Join-Path $root "qml") `
    (Join-Path $DistDir "TeleNote.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed." }

# windeployqt copies the Qt plugins/QML modules next to the executable, but
# without this file Qt still looks for them inside its build-time prefix.
@"
[Paths]
Prefix = .
Plugins = .
QmlImports = qml
"@ | Set-Content -Path (Join-Path $DistDir "qt.conf") -Encoding ascii

if (Test-Path (Join-Path $root "README.md")) {
    Copy-Item (Join-Path $root "README.md") $DistDir
}

# Keep the MIT notice and third-party license texts with the binaries.
foreach ($notice in @("LICENSE", "THIRD_PARTY_NOTICES.md")) {
    $source = Join-Path $root $notice
    if (Test-Path $source) { Copy-Item $source $DistDir }
}
$ofl = Join-Path $root "resources\fonts\OFL.txt"
if (Test-Path $ofl) {
    Copy-Item $ofl (Join-Path $DistDir "VAZIRMATN-OFL.txt")
}

if ($Zip) {
    $zipPath = Join-Path $root "dist\TeleNote-1.0.0-win64.zip"
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
    Write-Host "==> Creating $zipPath" -ForegroundColor Cyan
    Compress-Archive -Path "$DistDir\*" -DestinationPath $zipPath -CompressionLevel Optimal
}

Write-Host ""
Write-Host "Done. Run: $DistDir\TeleNote.exe" -ForegroundColor Green
