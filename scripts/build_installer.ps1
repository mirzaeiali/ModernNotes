<#
.SYNOPSIS
    Builds the portable ModernNotes runtime and the Windows installer.

.DESCRIPTION
    Runs scripts\deploy.ps1 to stage every Qt DLL, QML module, plugin, ICU
    library, compiler runtime and Qt translation, then compiles
    packaging\windows\ModernNotes.iss with Inno Setup.

    The resulting installer is dist\ModernNotes-Setup-x64.exe. It installs for
    the current user by default, adds a Start Menu shortcut, offers an optional
    desktop shortcut and includes an uninstaller. User notes remain in the
    application-data directory across upgrades and uninstalls.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\build_installer.ps1 -SkipDeploy
#>
param(
    [string]$QtRoot = "C:\msys64\mingw64",
    [string]$BuildDir = "",
    [string]$QtTranslationsDir = "",
    [string]$InnoSetup = "",
    [switch]$SkipDeploy,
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
$issVersion = (Select-String -Path $iss -Pattern '#define MyAppVersion "([^"]+)"').Matches[0].Groups[1].Value
if ($version -ne $issVersion) {
    throw "Version mismatch: CMakeLists.txt has $version but ModernNotes.iss has $issVersion."
}

if (-not $SkipDeploy) {
    $deployArgs = @{
        QtRoot = $QtRoot
        BuildDir = $BuildDir
        DistDir = $distDir
    }
    if ($QtTranslationsDir) { $deployArgs.QtTranslationsDir = $QtTranslationsDir }
    if ($Zip) { $deployArgs.Zip = $true }
    & (Join-Path $PSScriptRoot "deploy.ps1") @deployArgs
    if ($LASTEXITCODE -ne 0) { throw "Deployment failed." }
}
if (-not (Test-Path (Join-Path $distDir "ModernNotes.exe"))) {
    throw "The staged application was not found at $distDir."
}

Write-Host "==> Compiling the installer" -ForegroundColor Cyan
& $iscc $iss
if ($LASTEXITCODE -ne 0) { throw "Inno Setup compilation failed." }
if (-not (Test-Path $setup)) { throw "Installer was not produced at $setup." }

$hash = (Get-FileHash -Algorithm SHA256 $setup).Hash.ToLowerInvariant()
$size = [math]::Round((Get-Item $setup).Length / 1MB, 1)
Write-Host ""
Write-Host "Installer: $setup" -ForegroundColor Green
Write-Host "Version:   $version"
Write-Host "Size:      $size MiB"
Write-Host "SHA-256:   $hash"
