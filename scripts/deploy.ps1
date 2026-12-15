<#
.SYNOPSIS
    Builds ModernNotes in Release mode and produces a self-contained folder that
    runs on Windows machines without Qt, MinGW, MSYS2 or ICU installed.

.DESCRIPTION
    The Qt prefix is detected automatically from -QtRoot, MODERNNOTES_QT_ROOT,
    the MSYS2 environment (MINGW_PREFIX) or the usual MSYS2 installation
    directories. The script stages every Qt DLL, QML module, plugin, ICU
    library and compiler runtime, then resolves the import table of every PE
    file recursively and fails if a non-system DLL is missing.

    Output: dist\ModernNotes\ModernNotes.exe together with its complete runtime.
    The folder can be copied anywhere.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1 -QtRoot C:\msys64\mingw64 -Zip

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\deploy.ps1 -BuildDir build-release -SkipBuild -Zip

.NOTES
    -SkipBuild stages an existing Release build instead of configuring and
    building again. CI and the release workflow use this after their test build.
#>
param(
    [string]$QtRoot = "",
    [string]$BuildDir = "",
    [string]$DistDir = "",
    [string]$QtTranslationsDir = "",
    [switch]$SkipBuild,
    [switch]$Zip
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "windows_runtime.ps1")

$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDir) { $BuildDir = Join-Path $root "build-release" }
if (-not $DistDir) { $DistDir = Join-Path $root "dist\ModernNotes" }

$QtRoot = Resolve-QtRoot -Requested $QtRoot
$qtBin = Join-Path $QtRoot "bin"
$msysUsrBin = Join-Path (Split-Path -Parent $QtRoot) "usr\bin"

# Make sure the matching MinGW runtime and Qt tools are reachable while
# building. This PATH is only used by the build; the deployed application does
# not depend on it because every DLL is copied next to the executable.
$pathEntries = @($qtBin)
if (Test-Path $msysUsrBin) { $pathEntries += $msysUsrBin }
$env:PATH = (($pathEntries + $env:PATH) -join ";")

function Find-CMake {
    $candidates = New-Object System.Collections.Generic.List[string]
    $candidates.Add((Join-Path $qtBin "cmake.exe"))
    $candidates.Add("cmake")
    foreach ($pythonCmake in (Get-ChildItem "$env:APPDATA\Python\Python*\Scripts\cmake.exe" -ErrorAction SilentlyContinue)) {
        $candidates.Add($pythonCmake.FullName)
    }
    $candidates.Add("C:\msys64\mingw64\bin\cmake.exe")

    $tested = New-Object System.Collections.Generic.List[string]
    foreach ($candidate in $candidates) {
        $command = Get-Command $candidate -ErrorAction SilentlyContinue
        if (-not $command) { continue }
        # A partially upgraded MSYS2 installation can leave cmake.exe with
        # unresolved DLLs. Only accept a CMake that actually runs.
        $version = & $command.Source --version 2>$null
        if ($LASTEXITCODE -eq 0 -and $version) { return $command.Source }
        $tested.Add("$($command.Source) (exit $LASTEXITCODE)")
    }
    throw ("No working CMake was found. Checked: " + ($tested -join ", ") +
        ". Install CMake or the MSYS2 mingw-w64-x86_64-cmake package.")
}

Write-Host "==> Qt prefix: $QtRoot" -ForegroundColor Cyan
if ($SkipBuild) {
    $appBinary = Join-Path $BuildDir "ModernNotes.exe"
    if (-not (Test-Path $appBinary)) {
        throw ("-SkipBuild was requested but $appBinary does not exist. " +
            "Build the application first or omit -SkipBuild.")
    }

    # Debug builds link against Qt debug DLLs, which are not valid for a
    # distribution package. Refuse to stage them by accident.
    $cache = Join-Path $BuildDir "CMakeCache.txt"
    if (Test-Path $cache) {
        $buildType = Select-String -Path $cache -Pattern '^CMAKE_BUILD_TYPE:STRING=(.+)$' |
            Select-Object -First 1
        if ($buildType -and $buildType.Matches[0].Groups[1].Value -eq "Debug") {
            throw ("The existing build in $BuildDir is a Debug build. " +
                "Use a Release build for deployment.")
        }
    }
    Write-Host "==> Reusing the existing build in $BuildDir" -ForegroundColor Cyan
} else {
    $cmake = Find-CMake
    $compiler = Join-Path $qtBin "g++.exe"
    if (-not (Test-Path $compiler)) {
        throw "The MinGW compiler was not found at $compiler. Pass the matching -QtRoot."
    }

    Write-Host "==> Configuring Release build" -ForegroundColor Cyan
    & $cmake -S $root -B $BuildDir -G Ninja `
        -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_PREFIX_PATH="$($QtRoot.Replace('\','/'))" `
        -DCMAKE_CXX_COMPILER="$($compiler.Replace('\','/'))" `
        -DMODERNNOTES_BUILD_TESTS=OFF
    if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }

    Write-Host "==> Building" -ForegroundColor Cyan
    & $cmake --build $BuildDir --parallel 4
    if ($LASTEXITCODE -ne 0) { throw "Build failed." }
}

Write-Host "==> Collecting runtime files" -ForegroundColor Cyan
if (Test-Path $DistDir) { Remove-Item $DistDir -Recurse -Force }
New-Item -ItemType Directory -Path $DistDir -Force | Out-Null
Copy-Item (Join-Path $BuildDir "ModernNotes.exe") $DistDir

$distRoot = Split-Path -Parent $DistDir
New-Item -ItemType Directory -Path $distRoot -Force | Out-Null
$deployLog = Join-Path $distRoot "windeployqt.log"

# windeployqt writes ordinary warnings to stderr. With ErrorActionPreference
# set to Stop, Windows PowerShell turns those warnings into terminating errors,
# so relax it for the duration of the call and evaluate the real exit code.
$previousErrorAction = $ErrorActionPreference
$ErrorActionPreference = "Continue"
$deployOutput = & (Join-Path $qtBin "windeployqt.exe") `
    --release `
    --compiler-runtime `
    --skip-plugin-types qmltooling `
    --exclude-plugins qsqlodbc,qsvgicon,qsvg `
    --qmldir (Join-Path $root "qml") `
    (Join-Path $DistDir "ModernNotes.exe") 2>&1
$deployExit = $LASTEXITCODE
$ErrorActionPreference = $previousErrorAction
$deployOutput | Set-Content -Path $deployLog -Encoding utf8
$deployOutput | ForEach-Object { Write-Host "    $_" }
if ($deployExit -ne 0) { throw "windeployqt failed with exit code $deployExit. Log: $deployLog" }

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

# windeployqt does not always copy the offscreen platform plugin. Keep it so
# the bundle can be smoke-tested on CI and on machines without a desktop.
$platformSource = Join-Path $QtRoot "share\qt6\plugins\platforms"
if (-not (Test-Path $platformSource)) {
    $platformSource = Join-Path $QtRoot "plugins\platforms"
}
if (Test-Path (Join-Path $platformSource "qoffscreen.dll")) {
    $platformTarget = Join-Path $DistDir "platforms"
    New-Item -ItemType Directory -Path $platformTarget -Force | Out-Null
    Copy-Item (Join-Path $platformSource "qoffscreen.dll") $platformTarget -Force
}

# The MSYS2 mingw64 Qt package does not ship the optional Qt translations.
# Copy the Qt translation catalogs when a Qt translation directory is
# available; ModernNotes' own 26 UI languages are compiled into the executable.
$translationCandidates = @(
    $QtTranslationsDir,
    (Join-Path $QtRoot "share\qt6\translations"),
    (Join-Path $QtRoot "translations")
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

# ---------------------------------------------------------------------------
# Runtime closure: copy anything windeployqt missed from the same Qt prefix,
# then fail if a non-system import is still unresolved.
# ---------------------------------------------------------------------------
Write-Host "==> Verifying the runtime dependency closure" -ForegroundColor Cyan
$objdump = Resolve-Objdump -QtRoot $QtRoot
$check = Get-MissingRuntimeDlls -DistDir $DistDir -QtRoot $QtRoot -Objdump $objdump -RepairFromQt
if ($check.Repaired.Count -gt 0) {
    Write-Host "    recovered from Qt: $($check.Repaired -join ', ')" -ForegroundColor Yellow
}
if ($check.ParseFailures.Count -gt 0) {
    foreach ($failure in $check.ParseFailures) { throw "PE inspection failed: $failure" }
}
if ($check.Missing.Count -gt 0) {
    throw ("The staged runtime is incomplete. Missing non-system DLLs: " +
        ($check.Missing -join ", "))
}
Write-Host ("    {0} PE files, {1} bundled DLL names, {2} system DLL names - complete" -f `
    $check.Scanned, $check.Bundled.Count, $check.System.Count) -ForegroundColor Green

if ($Zip) {
    $cmakeFile = Get-Content (Join-Path $root "CMakeLists.txt") -Raw
    if ($cmakeFile -notmatch 'project\(ModernNotes VERSION ([0-9]+\.[0-9]+\.[0-9]+)') {
        throw "Could not read the project version from CMakeLists.txt."
    }
    $zipPath = Join-Path $root "dist\ModernNotes-$($Matches[1])-win64.zip"
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
    Write-Host "==> Creating $zipPath" -ForegroundColor Cyan
    Compress-Archive -Path "$DistDir\*" -DestinationPath $zipPath -CompressionLevel Optimal
    $zipHash = (Get-FileHash -Algorithm SHA256 $zipPath).Hash.ToLowerInvariant()
    $zipSize = [math]::Round((Get-Item $zipPath).Length / 1MB, 1)
    Write-Host "    Portable ZIP: $zipPath" -ForegroundColor Green
    Write-Host "    Size:         $zipSize MiB"
    Write-Host "    SHA-256:      $zipHash"
}

Write-Host ""
Write-Host "Done. Run: $DistDir\ModernNotes.exe" -ForegroundColor Green
Write-Host "Verify with: powershell -ExecutionPolicy Bypass -File scripts\verify_windows_bundle.ps1 -DistDir `"$DistDir`""
