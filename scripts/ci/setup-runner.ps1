<#
.SYNOPSIS
  Sets up a Windows 11 machine once as the GitLab runner "ClassicStudio": features, tools, compilers, ROMs, runner.
.DESCRIPTION
  Run it from a checkout, elevated, signed in as the account that will run the jobs. Everything stays under
  <RunnerRoot> (default C:\ClassicStudioRunner), in WSL and in the usual program folders, so jobs install nothing.
  It is safe to run again: what is there is skipped. After enabling Windows features it asks for a restart; run it
  again afterwards. The tool installer it calls asks you to type "I AGREE" itself.

  No ROMs or system disks are downloaded. -RomSource names a folder with your own copies, in these subfolders:
  amiga (the Amiga Files folder, with Shared\), mac, pcem, mame, cpm128, arclibre, dos-boot, msxdos, atari-tos.
.PARAMETER GitLabUrl   Register the runner with this GitLab instance; the runner token is asked for, not echoed.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\ci\setup-runner.ps1 -RomSource E:\my-roms -GitLabUrl https://gitlab.com
#>
[CmdletBinding()]
param(
    [string]$RomSource,
    [string]$GitLabUrl,
    [string]$RunnerRoot,
    # b-em and trs80gp carry their makers' ROMs inside the download.
    [switch]$IncludeBundledRomEmulators,
    [switch]$SkipWslCompilers
)

$ErrorActionPreference = 'Stop'
if ($RunnerRoot) { $env:CLASSICSTUDIO_RUNNER_ROOT = $RunnerRoot }
. (Join-Path $PSScriptRoot 'common.ps1')

$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run this in an elevated PowerShell (Run as administrator).' }
function Step([string]$text) { Write-Host "`n==> $text" -ForegroundColor Cyan }

foreach ($folder in @($RunnerRoot, $RunnerTools, $RunnerRoms, $RunnerData)) { New-Item -ItemType Directory -Force $folder | Out-Null }
[Environment]::SetEnvironmentVariable('CLASSICSTUDIO_RUNNER_ROOT', $RunnerRoot, 'Machine')
$env:CLASSICSTUDIO_DATA_DIR = $RunnerData      # the tool installer writes its settings here

Step 'Windows features: WSL, virtual machine platform, Windows Sandbox'
$restart = $false
foreach ($feature in @('Microsoft-Windows-Subsystem-Linux', 'VirtualMachinePlatform', 'Containers-DisposableClientVM')) {
    $state = (Get-WindowsOptionalFeature -Online -FeatureName $feature).State
    if ($state -ne 'Enabled') {
        $result = Enable-WindowsOptionalFeature -Online -FeatureName $feature -All -NoRestart
        $restart = $restart -or $result.RestartNeeded
    }
    Write-Host "    $feature"
}
if ($restart) { Write-Host 'Restart Windows, then run this script again.' -ForegroundColor Yellow; exit 3010 }

Step 'General tools (winget)'
if (-not (Get-Command winget -ErrorAction SilentlyContinue)) { throw 'winget is missing: install "App Installer" from the Microsoft Store.' }
foreach ($package in @('Git.Git', 'Microsoft.DotNet.SDK.10', 'Python.Python.3.12', 'DenoLand.Deno', 'JRSoftware.InnoSetup')) {
    & winget install --id $package -e --silent --accept-package-agreements --accept-source-agreements
    Write-Host "    $package (winget exit $LASTEXITCODE)"
}
$env:PATH = [Environment]::GetEnvironmentVariable('PATH', 'Machine') + ';' + [Environment]::GetEnvironmentVariable('PATH', 'User')

Step "WSL distribution $(Get-WslDistro)"
& wsl.exe --update
& wsl.exe -d (Get-WslDistro) -u root -- true 2>$null
if ($LASTEXITCODE -ne 0) {
    & wsl.exe --install -d (Get-WslDistro) --no-launch
    $launcher = Get-Command ubuntu.exe -ErrorAction SilentlyContinue
    if ($launcher) { & $launcher.Source install --root }
    & wsl.exe -d (Get-WslDistro) -u root -- true
    if ($LASTEXITCODE -ne 0) { throw "WSL $(Get-WslDistro) does not start. Run 'wsl --install -d $(Get-WslDistro)' once, then this script again." }
}
& wsl.exe -d (Get-WslDistro) -u root -- bash -lc 'apt-get update && apt-get install -y --no-install-recommends build-essential cmake git python3 hfsutils'
if ($LASTEXITCODE -ne 0) { Write-Warning 'apt-get failed in WSL; preflight.ps1 shows what is missing.' }

$installer = Join-Path $RepoRoot 'scripts\windows\install-tools.ps1'
function Install-Tools([string[]]$extra) {
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $installer -ToolsRoot $RunnerTools @extra
    if ($LASTEXITCODE -ne 0) { Write-Warning "The tool installer reported failures (exit $LASTEXITCODE); preflight.ps1 lists them." }
}
Step 'Emulators and compilers (the installer asks for I AGREE)'
Install-Tools @()
Step 'Optional tools: MinGW, DOSBox, Doxygen, PUAE and the WSL compilers (hours on the first run)'
$optional = @('mingw', 'dosbox', 'doxygen', 'puae')
if (-not $SkipWslCompilers) { $optional += 'retro68', 'amiga-gcc', 'riscos-gcc' }
if ($IncludeBundledRomEmulators) { $optional += 'b-em', 'trs80gp' }
Install-Tools @('-Components', ($optional -join ','))

if ($RomSource) {
    Step 'ROMs and system disks from your folder'
    foreach ($rom in $RomTable) {
        $from = Join-Path $RomSource $rom[0]
        $to = Join-Path $RunnerRoms $rom[0]
        if (Test-Path $from) {
            New-Item -ItemType Directory -Force $to | Out-Null
            Copy-Item (Join-Path $from '*') $to -Recurse -Force
            Write-Host "    $($rom[0])"
        }
    }
}
# Point the IDE settings at the ROM folders that have content.
$settingsFile = Join-Path $RunnerData 'settings.json'
$settings = if (Test-Path $settingsFile) { Get-Content $settingsFile -Raw | ConvertFrom-Json } else { [pscustomobject]@{ Version = 1 } }
if (-not $settings.PSObject.Properties['ToolPaths']) { $settings | Add-Member ToolPaths ([pscustomobject]@{}) }
foreach ($rom in $RomTable) {
    $folder = Join-Path $RunnerRoms $rom[0]
    if ((Test-Path $folder) -and (Get-ChildItem $folder -Recurse -File | Select-Object -First 1)) {
        $settings.ToolPaths | Add-Member -NotePropertyName $rom[1] -NotePropertyValue $folder -Force
    }
}
[IO.File]::WriteAllText($settingsFile, ($settings | ConvertTo-Json -Depth 12), (New-Object Text.UTF8Encoding($false)))

Step 'GitLab runner'
$runnerFolder = Join-Path $RunnerRoot 'gitlab-runner'
$runner = Join-Path $runnerFolder 'gitlab-runner.exe'
$config = Join-Path $runnerFolder 'config.toml'
if (-not (Test-Path $runner)) {
    New-Item -ItemType Directory -Force $runnerFolder | Out-Null
    $ProgressPreference = 'SilentlyContinue'
    Invoke-WebRequest 'https://gitlab-runner-downloads.s3.amazonaws.com/latest/binaries/gitlab-runner-windows-amd64.exe' -OutFile $runner -UseBasicParsing
}
if ($GitLabUrl -and -not ((Test-Path $config) -and (Select-String -Path $config -Pattern '\[\[runners\]\]' -Quiet))) {
    Write-Host 'Create the runner in GitLab first (Settings > CI/CD > Runners > New project runner), with the tag ClassicStudio.'
    $secure = Read-Host 'Runner authentication token' -AsSecureString
    $token = [Runtime.InteropServices.Marshal]::PtrToStringAuto([Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure))
    & $runner register --non-interactive --config $config --url $GitLabUrl --token $token --executor shell --shell powershell --name ClassicStudio
    if ($LASTEXITCODE -ne 0) { throw 'gitlab-runner register failed.' }
}
# Started at sign-in, not as a service: windows, emulators, WSL and Windows Sandbox need the user's desktop session.
$action = New-ScheduledTaskAction -Execute $runner -Argument "run --config `"$config`" --working-directory `"$runnerFolder`"" -WorkingDirectory $runnerFolder
$trigger = New-ScheduledTaskTrigger -AtLogOn -User "$env:USERDOMAIN\$env:USERNAME"
$taskSettings = New-ScheduledTaskSettingsSet -ExecutionTimeLimit ([TimeSpan]::Zero) -RestartCount 3 -RestartInterval (New-TimeSpan -Minutes 1)
Register-ScheduledTask -TaskName 'ClassicStudio runner' -Action $action -Trigger $trigger -Settings $taskSettings -Force | Out-Null
if (Test-Path $config) { Start-ScheduledTask -TaskName 'ClassicStudio runner' }

Step 'No sleep or screen-off while on mains power'
& powercfg.exe /change standby-timeout-ac 0
& powercfg.exe /change monitor-timeout-ac 0

Step 'Preflight'
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'preflight.ps1') -OutputDir (Join-Path $RunnerRoot 'preflight')
Write-Host "`nSend $(Join-Path $RunnerRoot 'preflight\preflight.md') to report the state of the runner."
Write-Host 'For unattended use after a restart, let this account sign in automatically (Sysinternals Autologon).'
