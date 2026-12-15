<#
.SYNOPSIS
    Verifies that a staged ModernNotes Windows folder is self-contained.

.DESCRIPTION
    Checks the required runtime files, resolves every PE import recursively
    against the staged folder and the Windows system directory, and optionally
    launches the application with a sanitized PATH (System32 only) to prove it
    does not depend on Qt, MinGW, MSYS2 or ICU from the developer machine.

    This script never downloads anything. With -RepairFromQt it copies missing
    DLLs from the configured Qt prefix, which must be the same Qt build that
    produced the executable.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\verify_windows_bundle.ps1 -DistDir dist\ModernNotes

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\verify_windows_bundle.ps1 -DistDir dist\ModernNotes -SkipSmokeTest
#>
param(
    [Parameter(Mandatory = $true)][string]$DistDir,
    [string]$QtRoot = "",
    [string]$Objdump = "",
    [switch]$SkipDependencyCheck,
    [switch]$SkipSmokeTest,
    [int]$SmokeSeconds = 60,
    [int]$SmokeRuns = 2,
    [switch]$RepairFromQt
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "windows_runtime.ps1")

if (-not (Test-Path $DistDir)) { throw "Staged folder was not found: $DistDir" }
$DistDir = (Resolve-Path $DistDir).Path
$QtRoot = Resolve-QtRoot -Requested $QtRoot

$failures = New-Object System.Collections.Generic.List[string]
$warnings = New-Object System.Collections.Generic.List[string]

function Write-Pass {
    param([string]$Message)
    Write-Host "PASS  $Message" -ForegroundColor Green
}

function Write-Fail {
    param([string]$Message)
    $script:failures.Add($Message)
    Write-Host "FAIL  $Message" -ForegroundColor Red
}

function Write-WarningLine {
    param([string]$Message)
    $script:warnings.Add($Message)
    Write-Host "WARN  $Message" -ForegroundColor Yellow
}

Write-Host "==> Verifying $DistDir" -ForegroundColor Cyan

# ---------------------------------------------------------------------------
# Required runtime files
# ---------------------------------------------------------------------------
$required = @(
    "ModernNotes.exe",
    "qt.conf",
    "platforms\qwindows.dll",
    "sqldrivers\qsqlite.dll",
    "imageformats\qjpeg.dll",
    "libstdc++-6.dll",
    "libgcc_s_seh-1.dll",
    "libwinpthread-1.dll",
    "libicuuc*.dll",
    "libicuin*.dll",
    "libicudt*.dll",
    "qml\QtQuick\qmldir",
    "qml\QtQuick\Controls\qmldir",
    "qml\QtQuick\Controls\Basic\qmldir",
    "qml\QtQuick\Layouts\qmldir",
    "qml\QtQuick\Window\qmldir",
    "qml\QtQml\qmldir"
)

foreach ($item in $required) {
    if ($item.Contains("*")) {
        $match = Get-ChildItem -Path $DistDir -Filter $item -File -ErrorAction SilentlyContinue |
            Select-Object -First 1
        if ($match) { Write-Pass "present: $($match.Name)" }
        else { Write-Fail "missing required file: $item" }
        continue
    }

    if (Test-Path (Join-Path $DistDir $item)) {
        Write-Pass "present: $item"
    } else {
        Write-Fail "missing required file: $item"
    }
}

if (-not (Test-Path (Join-Path $DistDir "platforms\qoffscreen.dll"))) {
    Write-WarningLine "platforms\qoffscreen.dll is not staged; headless smoke tests need it."
}
if (-not (Test-Path (Join-Path $DistDir "translations"))) {
    Write-WarningLine "Qt translation catalogs are not staged. Application translations are embedded."
}
if (-not (Test-Path (Join-Path $DistDir "licenses"))) {
    Write-WarningLine "Third-party license texts are not staged."
}

# ---------------------------------------------------------------------------
# Recursive PE import resolution
# ---------------------------------------------------------------------------
if (-not $SkipDependencyCheck) {
    if (-not $Objdump) { $Objdump = Resolve-Objdump -QtRoot $QtRoot }
    Write-Host "==> Resolving PE imports with $Objdump" -ForegroundColor Cyan
    $check = Get-MissingRuntimeDlls -DistDir $DistDir -QtRoot $QtRoot -Objdump $Objdump `
        -RepairFromQt:$RepairFromQt

    if ($check.Repaired.Count -gt 0) {
        Write-Host "     copied missing runtime DLLs from Qt: $($check.Repaired -join ', ')" -ForegroundColor Yellow
    }
    if ($check.ParseFailures.Count -gt 0) {
        foreach ($failure in $check.ParseFailures) { Write-Fail "PE parse failure: $failure" }
    }

    Write-Host ("     scanned {0} PE files; {1} bundled DLL names, {2} system DLL names" -f `
        $check.Scanned, $check.Bundled.Count, $check.System.Count)

    if ($check.Missing.Count -gt 0) {
        foreach ($name in $check.Missing) { Write-Fail "missing non-system runtime DLL: $name" }
    } else {
        Write-Pass "every non-system import resolves inside the bundle"
    }
}

# ---------------------------------------------------------------------------
# Clean-PATH launch, SQLite and restart smoke test
# ---------------------------------------------------------------------------
if (-not $SkipSmokeTest) {
    Write-Host "==> Launching with a sanitized PATH (System32 only)" -ForegroundColor Cyan
    $sqlite3 = Resolve-Sqlite3 -QtRoot $QtRoot
    $smoke = Invoke-BundleSmokeTest -DistDir $DistDir -Seconds $SmokeSeconds -Runs $SmokeRuns -Sqlite3 $sqlite3
    foreach ($detail in $smoke.Details) { Write-Host "     $detail" }
    if ($smoke.Success) {
        Write-Pass "application started, loaded QML, opened SQLite and restarted"
    } else {
        Write-Fail "clean-PATH smoke test failed: $($smoke.Message)"
    }
}

# ---------------------------------------------------------------------------
# Summary
# ---------------------------------------------------------------------------
Write-Host ""
if ($warnings.Count -gt 0) {
    Write-Host "Warnings: $($warnings.Count)" -ForegroundColor Yellow
}
if ($failures.Count -gt 0) {
    Write-Host "RESULT: FAIL ($($failures.Count) problem(s))" -ForegroundColor Red
    exit 1
}

Write-Host "RESULT: PASS - the Windows bundle is self-contained." -ForegroundColor Green
exit 0
