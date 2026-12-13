<#
.SYNOPSIS
    Builds ModernNotes in Release mode and produces a self-contained folder that
    runs on Windows machines without Qt or MSYS2 installed.

.DESCRIPTION
    Requires Qt 6 (MinGW build) and CMake. By default the script expects the
    MSYS2 toolchain at C:\msys64\mingw64 and CMake on PATH (or CMake installed
    through the Python launcher, as on the development machine).

    Output: dist\ModernNotes\ModernNotes.exe together with every Qt DLL, QML module
    and compiler runtime it needs. The folder can be copied anywhere.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1
#>
param(
    [string]$QtRoot = "C:\msys64\mingw64",
    [string]$BuildDir = "",
    [string]$DistDir = "",
    [string]$QtTranslationsDir = "",
    [switch]$Zip
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDir) { $BuildDir = Join-Path $root "build-release" }
if (-not $DistDir) { $DistDir = Join-Path $root "dist\ModernNotes" }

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
    -DMODERNNOTES_BUILD_TESTS=OFF
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }

Write-Host "==> Building" -ForegroundColor Cyan
& $cmake --build $BuildDir --parallel 4
if ($LASTEXITCODE -ne 0) { throw "Build failed." }

Write-Host "==> Collecting runtime files" -ForegroundColor Cyan
if (Test-Path $DistDir) { Remove-Item $DistDir -Recurse -Force }
New-Item -ItemType Directory -Path $DistDir -Force | Out-Null
Copy-Item (Join-Path $BuildDir "ModernNotes.exe") $DistDir

& (Join-Path $qtBin "windeployqt.exe") `
    --release `
    --compiler-runtime `
    --skip-plugin-types qmltooling `
    --exclude-plugins qsqlodbc,qsvgicon,qsvg `
    --qmldir (Join-Path $root "qml") `
    (Join-Path $DistDir "ModernNotes.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed." }

# ModernNotes explicitly uses the Basic Quick Controls style. Remove the other
# style modules and the QML debugger so the distribution does not carry unused
# libraries or development-only tooling.
$unusedStyles = @("FluentWinUI3", "Fusion", "Imagine", "Material", "Universal",
                  "Windows", "Native")
foreach ($style in $unusedStyles) {
    $styleQml = Join-Path $DistDir "qml\QtQuick\Controls\$style"
    if (Test-Path $styleQml) { Remove-Item $styleQml -Recurse -Force }
    Get-ChildItem $DistDir -Filter "Qt6QuickControls2$style*.dll" -File |
        Remove-Item -Force
}
$nativeStyleQml = Join-Path $DistDir "qml\QtQuick\NativeStyle"
if (Test-Path $nativeStyleQml) { Remove-Item $nativeStyleQml -Recurse -Force }
$nativeStyleDll = Join-Path $DistDir "Qt6QuickNativeStyle.dll"
if (Test-Path $nativeStyleDll) { Remove-Item $nativeStyleDll -Force }
foreach ($toolingPath in @("qmltooling", "qml\QtQuick\tooling",
                           "qml\QtQml\DesignSupport")) {
    $target = Join-Path $DistDir $toolingPath
    if (Test-Path $target) { Remove-Item $target -Recurse -Force }
}

# The MSYS2 mingw64 Qt package does not ship the optional Qt translations.
# Copy the Qt translation catalogs when a Qt translation directory is
# available; ModernNotes' own 26 UI languages are compiled into the executable.
$translationCandidates = @(
    $QtTranslationsDir,
    (Join-Path $QtRoot "share\qt6\translations")
) | Where-Object { $_ -and (Test-Path $_) }
$translationSource = $translationCandidates | Where-Object {
    Get-ChildItem $_ -Filter "qtbase_*.qm" -File -ErrorAction SilentlyContinue
} | Select-Object -First 1
if ($translationSource) {
    $translationTarget = Join-Path $DistDir "translations"
    New-Item -ItemType Directory -Path $translationTarget -Force | Out-Null
    Get-ChildItem $translationSource -Filter "qt*.qm" -File |
        Copy-Item -Destination $translationTarget -Force
    Write-Host "    Qt translations: $translationSource"
} else {
    Write-Warning "No Qt translation catalogs found. Install qt6-translations or pass -QtTranslationsDir."
}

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

# Qt and the MinGW runtime are redistributed as DLLs. Keep their license texts
# next to the application so the portable folder is self-contained.
$licenseRoot = Join-Path $QtRoot "share\licenses"
$licensePackages = @("qt6-base", "qt6-declarative",
                     "libgcc", "libstdc++", "libwinpthread",
                     "sqlite3", "zlib", "libpng", "libjpeg-turbo", "freetype",
                     "harfbuzz", "graphite2", "pcre2", "md4c",
                     "double-conversion", "libb2", "brotli", "bzip2", "glib2",
                     "gettext-runtime", "libiconv", "libffi", "zstd")
if (Test-Path $licenseRoot) {
    foreach ($package in $licensePackages) {
        $source = Join-Path $licenseRoot $package
        if (-not (Test-Path $source)) { continue }
        $target = Join-Path $DistDir "licenses\$package"
        New-Item -ItemType Directory -Path $target -Force | Out-Null
        Copy-Item (Join-Path $source "*") $target -Recurse -Force
    }
}

# ICU keeps its license under a versioned share directory rather than the
# package-license tree used by the other MSYS2 packages.
$icuLicense = Get-ChildItem (Join-Path $QtRoot "share\icu") -Filter "LICENSE" `
    -File -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
if ($icuLicense) {
    $icuTarget = Join-Path $DistDir "licenses\icu"
    New-Item -ItemType Directory -Path $icuTarget -Force | Out-Null
    Copy-Item $icuLicense.FullName (Join-Path $icuTarget "LICENSE") -Force
}

if ($Zip) {
    $cmakeFile = Get-Content (Join-Path $root "CMakeLists.txt") -Raw
    if ($cmakeFile -notmatch 'project\(ModernNotes VERSION ([0-9]+\.[0-9]+\.[0-9]+)') {
        throw "Could not read the project version from CMakeLists.txt."
    }
    $zipPath = Join-Path $root "dist\ModernNotes-$($Matches[1])-win64.zip"
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
    Write-Host "==> Creating $zipPath" -ForegroundColor Cyan
    Compress-Archive -Path "$DistDir\*" -DestinationPath $zipPath -CompressionLevel Optimal
}

Write-Host ""
Write-Host "Done. Run: $DistDir\ModernNotes.exe" -ForegroundColor Green
