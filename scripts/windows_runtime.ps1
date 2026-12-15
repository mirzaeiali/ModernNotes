# Shared helpers for the Windows deployment pipeline.
#
# The functions in this file are dot-sourced by deploy.ps1,
# verify_windows_bundle.ps1 and test_windows_artifacts.ps1 so that all three use
# the same Qt detection and PE import inspection logic. They are read-only
# except for Invoke-RuntimeDependencyCheck -RepairFromQt, which copies missing
# DLLs from the Qt prefix into the staged folder.

function Resolve-QtRoot {
    [CmdletBinding()]
    param([string]$Requested = "")

    $candidates = New-Object System.Collections.Generic.List[string]
    function Add-Candidate {
        param([string]$Path)
        if ($Path) { $candidates.Add($Path) }
    }

    Add-Candidate $Requested
    Add-Candidate $env:MODERNNOTES_QT_ROOT
    if ($env:MSYS2_LOCATION) { Add-Candidate (Join-Path $env:MSYS2_LOCATION "mingw64") }

    # msys2/setup-msys2 exports MINGW_PREFIX as an MSYS path such as /mingw64.
    # Convert it against the MSYS2 installation roots we can discover.
    if ($env:MINGW_PREFIX) {
        $prefix = $env:MINGW_PREFIX
        if ($prefix -match '^/(.+)$') {
            $suffix = $Matches[1] -replace '/', '\'
            $bases = New-Object System.Collections.Generic.List[string]
            foreach ($exeName in @("cygpath.exe", "bash.exe")) {
                $command = Get-Command $exeName -ErrorAction SilentlyContinue
                if ($command) {
                    $bin = Split-Path -Parent $command.Source
                    $bases.Add((Split-Path -Parent (Split-Path -Parent $bin)))
                }
            }
            foreach ($base in @("C:\msys64", "D:\a\_temp\msys64", "C:\tools\msys64")) {
                $bases.Add($base)
            }
            foreach ($base in $bases) { Add-Candidate (Join-Path $base $suffix) }
        } else {
            Add-Candidate $prefix
        }
    }

    $windeployqt = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
    if ($windeployqt) {
        Add-Candidate (Split-Path -Parent (Split-Path -Parent $windeployqt.Source))
    }

    foreach ($base in @(
        "$env:SystemDrive\msys64\mingw64",
        "C:\msys64\mingw64",
        "D:\a\_temp\msys64\mingw64",
        "C:\tools\msys64\mingw64",
        "$env:USERPROFILE\msys64\mingw64"
    )) {
        Add-Candidate $base
    }

    $checked = New-Object System.Collections.Generic.List[string]
    foreach ($candidate in $candidates) {
        if (-not $candidate) { continue }
        if (Test-Path (Join-Path $candidate "bin\windeployqt.exe")) {
            return (Resolve-Path $candidate).Path
        }
        $checked.Add($candidate)
    }

    throw ("windeployqt.exe was not found. Pass -QtRoot <path-to-qt-prefix> " +
        "or add the Qt bin directory to PATH. Checked: " + ($checked -join ", "))
}

function Resolve-Objdump {
    param([string]$QtRoot = "")

    $candidates = New-Object System.Collections.Generic.List[string]
    if ($QtRoot) { $candidates.Add((Join-Path $QtRoot "bin\objdump.exe")) }
    $command = Get-Command objdump.exe -ErrorAction SilentlyContinue
    if ($command) { $candidates.Add($command.Source) }
    $candidates.Add("C:\msys64\mingw64\bin\objdump.exe")
    $candidates.Add("D:\a\_temp\msys64\mingw64\bin\objdump.exe")

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { return $candidate }
    }
    throw "objdump.exe was not found. Install the MinGW binutils or pass -QtRoot."
}

function Resolve-Sqlite3 {
    param([string]$QtRoot = "")

    $candidates = New-Object System.Collections.Generic.List[string]
    if ($QtRoot) { $candidates.Add((Join-Path $QtRoot "bin\sqlite3.exe")) }
    $command = Get-Command sqlite3.exe -ErrorAction SilentlyContinue
    if ($command) { $candidates.Add($command.Source) }
    $candidates.Add("C:\msys64\mingw64\bin\sqlite3.exe")

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { return $candidate }
    }
    return $null
}

function Get-PeImports {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][string]$Objdump
    )

    $lines = & $Objdump -p $Path 2>$null
    if ($LASTEXITCODE -ne 0) {
        throw "objdump failed to read $Path (exit code $LASTEXITCODE)."
    }

    $imports = New-Object System.Collections.Generic.List[string]
    foreach ($line in $lines) {
        if ($line -match '^\s*DLL Name:\s*(\S+)\s*$') {
            $imports.Add($Matches[1])
        }
    }
    return $imports
}

function Test-SystemDll {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][string]$SystemDir
    )

    # Windows API-set and extension contracts are resolved by the operating
    # system; they are not physical files that can or should be bundled.
    if ($Name -match '^(api-ms-|ext-ms-)') { return $true }
    return (Test-Path (Join-Path $SystemDir $Name))
}

function Get-BundleDllMap {
    param([Parameter(Mandatory = $true)][string]$DistDir)

    $map = @{}
    $files = Get-ChildItem -Path $DistDir -Recurse -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Extension -eq ".dll" }
    foreach ($file in $files) { $map[$file.Name] = $file.FullName }

    # The application directory is the first place the Windows loader looks.
    foreach ($file in (Get-ChildItem -Path $DistDir -File -Filter "*.dll" -ErrorAction SilentlyContinue)) {
        $map[$file.Name] = $file.FullName
    }
    return $map
}

function Get-MissingRuntimeDlls {
    <#
        Recursively resolves the import table of every PE file in the staged
        folder against the folder itself and the Windows system directory.

        -RepairFromQt copies unresolved non-system DLLs from the Qt prefix
        (bin and sibling usr\bin) and rescans them. This closes gaps left by
        windeployqt without ever downloading third-party binaries.
    #>
    [CmdletBinding()]
    param(
        [Parameter(Mandatory = $true)][string]$DistDir,
        [string]$QtRoot = "",
        [string]$Objdump = "",
        [string]$SystemDir = "",
        [switch]$RepairFromQt
    )

    if (-not (Test-Path $DistDir)) {
        throw "Staged folder was not found: $DistDir"
    }
    $root = (Resolve-Path $DistDir).Path
    if (-not $SystemDir) { $SystemDir = Join-Path $env:SystemRoot "System32" }
    if (-not (Test-Path $SystemDir)) { throw "Windows system directory not found: $SystemDir" }
    $SystemDir = (Resolve-Path $SystemDir).Path
    if (-not $Objdump) { $Objdump = Resolve-Objdump -QtRoot $QtRoot }

    $repairSources = New-Object System.Collections.Generic.List[string]
    if ($RepairFromQt -and $QtRoot) {
        $repairSources.Add((Join-Path $QtRoot "bin"))
        $repairSources.Add((Join-Path (Split-Path -Parent $QtRoot) "usr\bin"))
    }

    $dllMap = Get-BundleDllMap -DistDir $root
    $queue = New-Object System.Collections.Generic.Queue[string]
    $scanned = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    $missing = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    $bundled = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    $system = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    $repaired = New-Object System.Collections.Generic.List[string]
    $parseFailures = New-Object System.Collections.Generic.List[string]

    $peFiles = Get-ChildItem -Path $root -Recurse -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Extension -eq ".exe" -or $_.Extension -eq ".dll" }
    foreach ($file in $peFiles) {
        if ($scanned.Add($file.FullName)) { $queue.Enqueue($file.FullName) }
    }

    while ($queue.Count -gt 0) {
        $current = $queue.Dequeue()
        try {
            $imports = Get-PeImports -Path $current -Objdump $Objdump
        } catch {
            $parseFailures.Add($_.Exception.Message)
            continue
        }

        foreach ($name in $imports) {
            if ($dllMap.ContainsKey($name)) {
                [void]$bundled.Add($name)
                $resolved = $dllMap[$name]
                if ($scanned.Add($resolved)) { $queue.Enqueue($resolved) }
                continue
            }

            if (Test-SystemDll -Name $name -SystemDir $SystemDir) {
                [void]$system.Add($name)
                continue
            }

            $copied = $false
            foreach ($sourceDir in $repairSources) {
                $source = Join-Path $sourceDir $name
                if (-not (Test-Path $source)) { continue }
                $destination = Join-Path $root $name
                Copy-Item $source $destination -Force
                $dllMap[$name] = $destination
                $repaired.Add($name)
                [void]$bundled.Add($name)
                if ($scanned.Add($destination)) { $queue.Enqueue($destination) }
                $copied = $true
                break
            }
            if (-not $copied) { [void]$missing.Add($name) }
        }
    }

    return [pscustomobject]@{
        DistDir       = $root
        PeFiles       = @($peFiles).Count
        Scanned       = $scanned.Count
        Bundled       = @($bundled)
        System        = @($system)
        Repaired      = @($repaired)
        Missing       = @($missing)
        ParseFailures = @($parseFailures)
    }
}

function Invoke-BundleSmokeTest {
    <#
        Launches a staged or installed ModernNotes with a sanitized PATH that
        contains only the Windows system directories. Qt, MinGW, MSYS2 and ICU
        cannot leak in from the developer environment.

        The database path is redirected to a temporary folder so the real user
        profile is never touched. Running the executable twice against the same
        database also verifies restart behaviour and SQLite recovery.
    #>
    [CmdletBinding()]
    param(
        [Parameter(Mandatory = $true)][string]$DistDir,
        [int]$Seconds = 60,
        [int]$Runs = 2,
        [string]$DatabasePath = "",
        [string]$Sqlite3 = ""
    )

    $exe = Join-Path $DistDir "ModernNotes.exe"
    if (-not (Test-Path $exe)) {
        return [pscustomobject]@{
            Success = $false
            Message = "ModernNotes.exe was not found in $DistDir."
        }
    }

    $tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("modernnotes-smoke-" + [Guid]::NewGuid().ToString("N"))
    New-Item -ItemType Directory -Path $tempRoot -Force | Out-Null
    if (-not $DatabasePath) { $DatabasePath = Join-Path $tempRoot "notes.db" }

    $results = New-Object System.Collections.Generic.List[string]
    $success = $true
    $exitCode = $null
    $integrity = "not checked"

    try {
        for ($run = 1; $run -le $Runs; $run++) {
            $info = New-Object System.Diagnostics.ProcessStartInfo
            $info.FileName = $exe
            $info.WorkingDirectory = (Resolve-Path $DistDir).Path
            $info.UseShellExecute = $false
            $info.CreateNoWindow = $true
            $info.EnvironmentVariables["PATH"] = "$env:SystemRoot\System32;$env:SystemRoot"
            $info.EnvironmentVariables["QT_QPA_PLATFORM"] = "offscreen"
            $info.EnvironmentVariables["MN_DATABASE_PATH"] = $DatabasePath
            $info.EnvironmentVariables["MN_SMOKE_TEST"] = "1"

            # Explicitly remove variables that could point Qt at a development
            # installation instead of the copy next to the executable.
            foreach ($name in @("QT_PLUGIN_PATH", "QML_IMPORT_PATH", "QML2_IMPORT_PATH",
                                "QT_QPA_PLATFORM_PLUGIN_PATH", "MINGW_PREFIX", "MSYSTEM")) {
                [void]$info.EnvironmentVariables.Remove($name)
            }

            $process = $null
            $stopwatch = [System.Diagnostics.Stopwatch]::StartNew()
            try {
                $process = [System.Diagnostics.Process]::Start($info)
                $exited = $process.WaitForExit($Seconds * 1000)
                $stopwatch.Stop()
                if (-not $exited) {
                    $success = $false
                    $results.Add("run $run did not finish within $Seconds s (possible hang)")
                    break
                }
                $exitCode = $process.ExitCode
                if ($exitCode -ne 0) {
                    $success = $false
                    $results.Add("run $run exited with code $exitCode (expected 0)")
                    break
                }
                $results.Add(("run {0} loaded QML and exited cleanly in {1} s" -f `
                    $run, [math]::Round($stopwatch.Elapsed.TotalSeconds, 1)))
            } catch {
                $success = $false
                $results.Add("run $run failed to start: $($_.Exception.Message)")
                break
            } finally {
                if ($process -and -not $process.HasExited) {
                    try {
                        $process.Kill()
                        [void]$process.WaitForExit(5000)
                    } catch {
                        $results.Add("run $run could not be stopped: $($_.Exception.Message)")
                    }
                }
                if ($process) { $process.Dispose() }
            }
        }

        if (-not (Test-Path $DatabasePath)) {
            $success = $false
            $results.Add("database file was not created: $DatabasePath")
        } else {
            $bytes = [System.IO.File]::ReadAllBytes($DatabasePath)
            $header = ""
            if ($bytes.Length -ge 16) {
                $header = [System.Text.Encoding]::ASCII.GetString($bytes, 0, 16)
            }
            if (-not $header.StartsWith("SQLite format 3")) {
                $success = $false
                $results.Add("database header is not a SQLite 3 header")
            } else {
                $results.Add("database created with a valid SQLite header")
            }
        }

        if ($Sqlite3 -and (Test-Path $Sqlite3) -and (Test-Path $DatabasePath)) {
            $integrity = (& $Sqlite3 $DatabasePath "PRAGMA integrity_check;" 2>$null | Select-Object -First 1)
            if ($integrity -ne "ok") {
                $success = $false
                $results.Add("PRAGMA integrity_check returned: $integrity")
            } else {
                $results.Add("PRAGMA integrity_check: ok")
            }
        }
    } finally {
        if (Test-Path $tempRoot) { Remove-Item $tempRoot -Recurse -Force -ErrorAction SilentlyContinue }
    }

    return [pscustomobject]@{
        Success     = $success
        Runs        = $Runs
        ExitCode    = $exitCode
        Integrity   = $integrity
        Details     = @($results)
        Message     = ($results -join "; ")
    }
}
