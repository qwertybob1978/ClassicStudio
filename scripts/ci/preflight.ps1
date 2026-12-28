<#
.SYNOPSIS
  Checks that a ClassicStudio CI runner is installed properly. Changes nothing.
.DESCRIPTION
  Run it by hand after setup-runner.ps1, as the account the GitLab runner uses, and pass on <OutputDir>\preflight.md.
  The report has no user name or profile path in it. Exit code 0: everything required is there; 1: something is not.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\ci\preflight.ps1
#>
[CmdletBinding()]
param([string]$OutputDir)

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'common.ps1')
if (-not $OutputDir) { $OutputDir = Join-Path $RepoRoot 'ci-out\preflight' }
New-Item -ItemType Directory -Force $OutputDir | Out-Null
Import-RunnerEnvironment
$checks = New-Object System.Collections.ArrayList

# A check returns a note on success and throws what is wrong.
function Check([string]$name, [bool]$required, [scriptblock]$test) {
    $status = 'ok'
    try { $detail = [string](& $test) }
    catch { $status = if ($required) { 'FAIL' } else { 'warn' }; $detail = $_.Exception.Message }
    $detail = Hide-Personal (($detail -replace '\s+', ' ').Trim())
    [void]$checks.Add([pscustomobject]@{ name = $name; status = $status; detail = $detail })
    $colour = @{ ok = 'Green'; warn = 'Yellow'; FAIL = 'Red' }[$status]
    Write-Host ('{0,-5} {1,-28} {2}' -f $status, $name, $detail) -ForegroundColor $colour
}

function Version-Of([string]$program, [string[]]$arguments) {
    if (-not (Get-Command $program -ErrorAction SilentlyContinue)) { throw "$program is not found" }
    $log = Join-Path $OutputDir 'probe.log'
    $code = Invoke-Logged (Get-Command $program).Source $arguments $log 2
    $first = Get-Content $log -ErrorAction SilentlyContinue | Where-Object { $_.Trim() } | Select-Object -First 1
    if ($code -ne 0) { throw "exit code $code : $first" }
    return $first
}

function Wsl-Run([string]$command) {
    $out = & wsl.exe -d (Get-WslDistro) -- bash -lc $command 2>&1
    if ($LASTEXITCODE -ne 0) { throw "in WSL: $($out -join ' ')" }
    return ($out | Select-Object -First 1)
}

# --- the machine --------------------------------------------------------------------------------------------------
Check 'windows 11' $true { $os = Get-CimInstance Win32_OperatingSystem; if ([int]$os.BuildNumber -lt 22000) { throw "$($os.Caption) is not Windows 11" }; "$($os.Caption) $($os.BuildNumber)" }
Check 'interactive session' $true {
    if ((Get-Process -Id $PID).SessionId -eq 0) { throw 'session 0: the runner runs as a service, so windows, emulators, WSL and Sandbox do not work. Run it as a logged-on user (see docs/ci.md).' }
    "session $((Get-Process -Id $PID).SessionId)"
}
Check 'free disk' $true { $d = New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($RunnerRoot)); $gb = [int]($d.AvailableFreeSpace / 1GB); if ($gb -lt 30) { throw "$gb GB free, 30 GB needed" }; "$gb GB" }
Check 'memory' $false { $gb = [int]((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB); if ($gb -lt 15) { throw "$gb GB: 16 GB advised" }; "$gb GB" }
Check 'windows sandbox' $true { if (-not (Test-Path "$env:SystemRoot\System32\WindowsSandbox.exe")) { throw 'the Windows Sandbox feature is not enabled' }; 'enabled' }
Check 'wsl' $true { Wsl-Run 'grep PRETTY /etc/os-release' }

# --- the general tools ----------------------------------------------------------------------------------------------
Check 'git' $true { Version-Of 'git.exe' @('--version') }
Check '.NET 10 SDK' $true { $v = Version-Of 'dotnet.exe' @('--version'); if ($v -notmatch '^10\.') { throw "found $v" }; $v }
Check 'python' $true { Version-Of 'python.exe' @('--version') }
Check 'deno' $true { Version-Of 'deno.exe' @('--version') }
Check 'gitlab-runner' $true { $exe = Join-Path $RunnerRoot 'gitlab-runner\gitlab-runner.exe'; if (-not (Test-Path $exe)) { throw 'not installed' }; Version-Of $exe @('--version') }
Check 'runner registered' $true { $toml = Join-Path $RunnerRoot 'gitlab-runner\config.toml'; if (-not (Test-Path $toml) -or -not (Select-String -Path $toml -Pattern '\[\[runners\]\]' -Quiet)) { throw 'no runner in config.toml' }; 'yes' }
Check 'runner start task' $true { $t = Get-ScheduledTask -TaskName 'ClassicStudio runner' -ErrorAction Stop; "$($t.State)" }
Check 'inno setup 6' $true {
    $iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe", "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") |
        Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $iscc) { throw 'ISCC.exe is not found' }; 'found'
}

# --- host compiler: compile and run a program -------------------------------------------------------------------------
Check 'mingw gcc compiles' $true {
    $src = Join-Path $OutputDir 'probe.c'; $exe = Join-Path $OutputDir 'probe.exe'
    Set-Content $src '#include <stdio.h>', 'int main(void) { puts("ok"); return 0; }' -Encoding ascii
    $code = Invoke-Logged $env:CMS_GCC @($src, '-o', $exe) (Join-Path $OutputDir 'probe.log') 2
    if ($code -ne 0 -or (& $exe) -ne 'ok') { throw "compile or run failed (exit $code)" }
    Remove-Item $src, $exe -Force; 'compiles and runs'
}

# --- the retro tools --------------------------------------------------------------------------------------------------
$paths = Read-ToolPaths
foreach ($tool in $ToolTable) {
    $id, $variable, $exe, $required = $tool
    Check "tool $id" $required {
        if (-not $paths.ContainsKey($id)) { throw 'not in the runner settings (run setup-runner.ps1)' }
        $target = if ($exe) { Join-Path $paths[$id] $exe } else { $paths[$id] }
        if (-not (Test-Path $target)) { throw "missing: $target" }
        $target
    }
}
Check 'cc65 runs' $true { Version-Of (Join-Path "$env:CC65_HOME" 'bin\cl65.exe') @('--version') }
Check 'atari gcc runs' $true { Version-Of (Join-Path "$env:ATARI_GCC_HOME" 'bin\m68k-atari-mintelf-gcc.exe') @('--version') }
Check 'open watcom runs' $true { $env:INCLUDE = "$env:WATCOM\H"; $w = Join-Path "$env:WATCOM" 'binnt64\wcc.exe'; if (-not (Test-Path $w)) { throw "missing: $w" }; 'found' }

# --- compilers inside WSL -----------------------------------------------------------------------------------------------
Check 'wsl amiga-gcc' $true { Wsl-Run '~/amiga/opt/bin/m68k-amigaos-gcc --version' }
Check 'wsl retro68' $true { Wsl-Run '~/retro68-build/toolchain/bin/m68k-apple-macos-gcc --version' }
Check 'wsl riscos gcc' $true { Wsl-Run 'test -x ~/riscos-apcs26/bin/drlink && ~/riscos-apcs26/bin/gcc --version' }
Check 'wsl cmake' $true { Wsl-Run 'cmake --version' }

# --- ROMs and system disks: only counted, never listed ------------------------------------------------------------------
foreach ($rom in $RomTable) {
    $required = $rom[0] -in @('amiga', 'mac')
    Check "roms $($rom[0])" $required {
        $folder = Join-Path $RunnerRoms $rom[0]
        $count = @(Get-ChildItem $folder -Recurse -File -ErrorAction SilentlyContinue).Count
        if ($count -eq 0) { throw 'empty: tests that need it are not covered' }
        "$count file(s)"
    }
}

# --- report ---------------------------------------------------------------------------------------------------------
Remove-Item (Join-Path $OutputDir 'probe.log') -Force -ErrorAction SilentlyContinue
$failed = @($checks | Where-Object status -eq 'FAIL').Count
$warned = @($checks | Where-Object status -eq 'warn').Count
$lines = @('# Runner preflight', '', "Date: $(Get-Date -Format s). Required failures: $failed. Warnings: $warned.", '', '| Result | Check | Detail |', '|---|---|---|')
$lines += $checks | Sort-Object @{ e = { @{ FAIL = 0; warn = 1; ok = 2 }[$_.status] } } | ForEach-Object { "| $($_.status) | $($_.name) | $($_.detail -replace '\|', '/') |" }
Set-Content (Join-Path $OutputDir 'preflight.md') $lines -Encoding UTF8
$results = @($checks | ForEach-Object { [pscustomobject]@{ stage = 'preflight'; name = $_.name; status = @{ ok = 'passed'; warn = 'skipped'; FAIL = 'failed' }[$_.status]; detail = $_.detail; seconds = 0 } })
ConvertTo-Json -InputObject $results | Set-Content (Join-Path $OutputDir 'result.json') -Encoding UTF8
Write-Host "`nReport: $(Join-Path $OutputDir 'preflight.md')  ($failed failed, $warned warnings)"
exit ([int]($failed -gt 0))
