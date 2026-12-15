<#
.SYNOPSIS
    Builds the portable ModernNotes runtime and the Windows installer.

.DESCRIPTION
    Runs scripts\deploy.ps1 to stage every Qt DLL, QML module, plugin, ICU
    library, compiler runtime and Qt translation, verifies that the staged
    runtime is complete and launchable with a sanitized PATH, then compiles
    packaging\windows\ModernNotes.iss with Inno Setup.

    The resulting installer is dist\ModernNotes-Setup-x64.exe. It installs for
    the current user by default, adds a Start Menu shortcut, offers an optional
    desktop shortcut and includes an uninstaller. User notes remain in the
    application-data directory across upgrades and uninstalls.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1 -SkipDeploy

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1 -BuildDir build-release -SkipBuild -Zip

.NOTES
    -SkipBuild stages the existing Release build instead of rebuilding it. CI
    and the release workflow use this after their test build.
#>
param(
    [string]$QtRoot = "",
    [string]$BuildDir = "",
    [string]$QtTranslationsDir = "",
    [string]$InnoSetup = "",
    [switch]$SkipDeploy,
    [switch]$SkipBuild,
    [switch]$SkipVerify,
    [switch]$Zip
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
if (-not $BuildDir) { $BuildDir = Join-Path $root "build-release" }
$distDir = Join-Path $root "dist\ModernNotes"
$iss = Join-Path $root "packaging\windows\ModernNotes.iss"
$setup = Join-Path $root "dist\ModernNotes-Setup-x64.exe"

function Find-Iscc {
    param([string]$Explicit)
    $candidates = @(
        $Explicit,
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
        "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
        "C:\Program Files\Inno Setup 6\ISCC.exe"
    )
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { return $candidate }
    }
    $command = Get-Command iscc.exe -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }
    throw "Inno Setup ISCC.exe was not found. Install Inno Setup 6 or pass -InnoSetup <path>."
}

if (-not (Test-Path $iss)) { throw "Installer script not found: $iss" }
$iscc = Find-Iscc -Explicit $InnoSetup

$cmakeFile = Get-Content (Join-Path $root "CMakeLists.txt") -Raw
if ($cmakeFile -notmatch 'project\(ModernNotes VERSION ([0-9]+\.[0-9]+\.[0-9]+)') {
    throw "Could not read the project version from CMakeLists.txt."
}
$version = $Matches[1]

if (-not $SkipDeploy) {
    $deployArgs = @{
        QtRoot = $QtRoot
        BuildDir = $BuildDir
        DistDir = $distDir
    }
    if ($QtTranslationsDir) { $deployArgs.QtTranslationsDir = $QtTranslationsDir }
    if ($SkipBuild) { $deployArgs.SkipBuild = $true }
    if ($Zip) { $deployArgs.Zip = $true }
    & (Join-Path $PSScriptRoot "deploy.ps1") @deployArgs
}
if (-not (Test-Path (Join-Path $distDir "ModernNotes.exe"))) {
    throw "The staged application was not found at $distDir."
}

# Fail before packaging if the staged folder depends on the developer's Qt,
# MinGW or ICU installation. The smoke test launches the application with a
# PATH that contains only the Windows system directories.
if (-not $SkipVerify) {
    Write-Host "==> Verifying the staged runtime" -ForegroundColor Cyan
    & (Join-Path $PSScriptRoot "verify_windows_bundle.ps1") -DistDir $distDir -QtRoot $QtRoot
    if ($LASTEXITCODE -ne 0) {
        throw "Windows runtime verification failed. The installer was not built."
    }
}

Write-Host "==> Compiling the installer (version $version)" -ForegroundColor Cyan
& $iscc "/DMyAppVersion=$version" $iss
if ($LASTEXITCODE -ne 0) { throw "Inno Setup compilation failed." }
if (-not (Test-Path $setup)) { throw "Installer was not produced at $setup." }

# Inno Setup pads fixed-width version strings with spaces, so trim before comparing.
$setupVersion = (Get-Item $setup).VersionInfo.ProductVersion.Trim()
if ($setupVersion -ne $version) {
    throw "Installer version metadata is $setupVersion, expected $version."
}

$hash = (Get-FileHash -Algorithm SHA256 $setup).Hash.ToLowerInvariant()
$size = [math]::Round((Get-Item $setup).Length / 1MB, 1)
Write-Host ""
Write-Host "Installer: $setup" -ForegroundColor Green
Write-Host "Version:   $version"
Write-Host "Size:      $size MiB"
Write-Host "SHA-256:   $hash"

$zipPath = Join-Path $root "dist\ModernNotes-$version-win64.zip"
if (Test-Path $zipPath) {
    $zipHash = (Get-FileHash -Algorithm SHA256 $zipPath).Hash.ToLowerInvariant()
    $zipSize = [math]::Round((Get-Item $zipPath).Length / 1MB, 1)
    Write-Host "Portable:  $zipPath" -ForegroundColor Green
    Write-Host "Size:      $zipSize MiB"
    Write-Host "SHA-256:   $zipHash"
}
