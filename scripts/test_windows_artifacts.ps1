<#
.SYNOPSIS
    End-to-end test of the Windows release artifacts.

.DESCRIPTION
    Extracts the portable ZIP into a temporary folder, verifies that it is
    self-contained, then silently installs ModernNotes-Setup-x64.exe into a
    temporary directory, verifies the installed payload, launches it twice with
    a PATH that contains only System32, checks SQLite integrity and finally
    uninstalls it again.

    Refuses to touch the machine if ModernNotes is already installed for the
    current user or machine. The real %APPDATA%\ModernNotes profile is never
    used because the smoke test redirects MN_DATABASE_PATH to a temporary file.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\test_windows_artifacts.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\test_windows_artifacts.ps1 -Zip dist\ModernNotes-1.0.1-win64.zip -Setup dist\ModernNotes-Setup-x64.exe
#>
param(
    [string]$Zip = "",
    [string]$Setup = "",
    [string]$QtRoot = "",
    [int]$SmokeSeconds = 60,
    [switch]$KeepArtifacts
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "windows_runtime.ps1")

$root = Split-Path -Parent $PSScriptRoot
$cmakeFile = Get-Content (Join-Path $root "CMakeLists.txt") -Raw
if ($cmakeFile -notmatch 'project\(ModernNotes VERSION ([0-9]+\.[0-9]+\.[0-9]+)') {
    throw "Could not read the project version from CMakeLists.txt."
}
$version = $Matches[1]
if (-not $Zip) { $Zip = Join-Path $root "dist\ModernNotes-$version-win64.zip" }
if (-not $Setup) { $Setup = Join-Path $root "dist\ModernNotes-Setup-x64.exe" }

$QtRoot = Resolve-QtRoot -Requested $QtRoot
$verifyScript = Join-Path $PSScriptRoot "verify_windows_bundle.ps1"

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

function Invoke-BundleVerification {
    param([string]$BundleDir, [string]$Label)

    & $verifyScript -DistDir $BundleDir -QtRoot $QtRoot -SmokeSeconds $SmokeSeconds
    if ($LASTEXITCODE -ne 0) {
        Write-Fail "$Label verification failed."
    } else {
        Write-Pass "$Label verification passed."
    }
}

$tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("modernnotes-artifacts-" + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $tempRoot -Force | Out-Null
$installDir = Join-Path $tempRoot "installed"
$installLog = Join-Path $tempRoot "install.log"
$installed = $false

try {
    # -----------------------------------------------------------------------
    # Portable ZIP
    # -----------------------------------------------------------------------
    if (-not (Test-Path $Zip)) {
        Write-Fail "portable ZIP not found: $Zip"
    } else {
        Write-Host "==> Testing portable ZIP: $Zip" -ForegroundColor Cyan
        $zipDir = Join-Path $tempRoot "portable"
        Expand-Archive -LiteralPath $Zip -DestinationPath $zipDir -Force
        Write-Pass "ZIP extracted ($([math]::Round((Get-Item $Zip).Length / 1MB, 1)) MiB)"
        Invoke-BundleVerification -BundleDir $zipDir -Label "portable ZIP"
    }

    # -----------------------------------------------------------------------
    # Installer
    # -----------------------------------------------------------------------
    if (-not (Test-Path $Setup)) {
        Write-Fail "installer not found: $Setup"
    } else {
        Write-Host "==> Testing installer: $Setup" -ForegroundColor Cyan

        $uninstallKeyNames = @(
            "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{AC017EF8-6054-4302-AC78-A82BBEDD5A90}_is1",
            "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{AC017EF8-6054-4302-AC78-A82BBEDD5A90}_is1",
            "HKLM:\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\{AC017EF8-6054-4302-AC78-A82BBEDD5A90}_is1"
        )
        $existing = $uninstallKeyNames | Where-Object { Test-Path $_ } | Select-Object -First 1
        if ($existing) {
            Write-WarningLine "ModernNotes is already installed ($existing). Installer test skipped to avoid modifying that installation."
        } else {
            $arguments = @(
                "/VERYSILENT",
                "/SUPPRESSMSGBOXES",
                "/NORESTART",
                "/NOICONS",
                "/DIR=`"$installDir`"",
                "/LOG=`"$installLog`""
            )
            $process = Start-Process -FilePath $Setup -ArgumentList $arguments -Wait -PassThru
            if ($process.ExitCode -ne 0) {
                Write-Fail "installer exited with code $($process.ExitCode). Log: $installLog"
            } elseif (-not (Test-Path (Join-Path $installDir "ModernNotes.exe"))) {
                Write-Fail "installer did not place ModernNotes.exe in $installDir"
            } else {
                $installed = $true
                Write-Pass "installer completed and placed the application in a temporary directory"
                Invoke-BundleVerification -BundleDir $installDir -Label "installed payload"
            }
        }
    }
} finally {
    if ($installed) {
        Write-Host "==> Uninstalling the temporary installation" -ForegroundColor Cyan
        $uninstaller = Join-Path $installDir "unins000.exe"
        if (Test-Path $uninstaller) {
            $process = Start-Process -FilePath $uninstaller -ArgumentList @(
                "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART"
            ) -Wait -PassThru
            if ($process.ExitCode -eq 0) {
                Write-Pass "uninstaller completed"
            } else {
                Write-Fail "uninstaller exited with code $($process.ExitCode)"
            }
        } else {
            Write-Fail "uninstaller was not found at $uninstaller"
        }
        if (Test-Path $installDir) {
            Write-WarningLine "the temporary installation directory still exists: $installDir"
        }
    }

    if ($KeepArtifacts) {
        Write-Host "Temporary files kept at: $tempRoot"
    } elseif (Test-Path $tempRoot) {
        Remove-Item $tempRoot -Recurse -Force -ErrorAction SilentlyContinue
    }
}

Write-Host ""
if ($warnings.Count -gt 0) { Write-Host "Warnings: $($warnings.Count)" -ForegroundColor Yellow }
if ($failures.Count -gt 0) {
    Write-Host "RESULT: FAIL ($($failures.Count) problem(s))" -ForegroundColor Red
    exit 1
}
Write-Host "RESULT: PASS - portable ZIP and installer payloads both run without a development environment." -ForegroundColor Green
exit 0
