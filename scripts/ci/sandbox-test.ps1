# Tests the self-contained installer in a fresh Windows Sandbox. Writes <OutputDir>\result.json.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$InstallerDir, [Parameter(Mandatory)][string]$OutputDir, [int]$Minutes = 25)

$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $OutputDir | Out-Null
$OutputDir = (Resolve-Path $OutputDir).Path
Remove-Item (Join-Path $OutputDir 'guest.json'), (Join-Path $OutputDir 'result.json') -Force -ErrorAction SilentlyContinue
function Get-SandboxProcess { Get-Process -Name 'WindowsSandbox*' -ErrorAction SilentlyContinue }
function Save-Failure([string]$detail) {
    ConvertTo-Json -InputObject @([pscustomobject]@{ stage = 'sandbox'; name = 'sandbox'; status = 'failed'; detail = $detail; seconds = 0 }) |
        Set-Content (Join-Path $OutputDir 'result.json') -Encoding UTF8
}
# Only one sandbox can run; one that is already open is somebody else's and is left alone.
if (Get-SandboxProcess) { Save-Failure 'a Windows Sandbox is already open'; exit 1 }
if (-not (Test-Path "$env:SystemRoot\System32\WindowsSandbox.exe")) { Save-Failure 'Windows Sandbox is not enabled'; exit 1 }

function Folder([string]$host_, [string]$guest, [bool]$readOnly) {
    $safe = [Security.SecurityElement]::Escape((Resolve-Path $host_).Path)
    "<MappedFolder><HostFolder>$safe</HostFolder><SandboxFolder>$guest</SandboxFolder><ReadOnly>$($readOnly.ToString().ToLower())</ReadOnly></MappedFolder>"
}
$wsb = Join-Path $OutputDir 'installer-test.wsb'
@"
<Configuration>
  <Networking>Disable</Networking>
  <MappedFolders>
    $(Folder $InstallerDir 'C:\ci\in' $true)
    $(Folder $PSScriptRoot 'C:\ci\scripts' $true)
    $(Folder $OutputDir 'C:\ci\out' $false)
  </MappedFolders>
  <LogonCommand><Command>powershell.exe -NoProfile -ExecutionPolicy Bypass -File C:\ci\scripts\sandbox-guest.ps1</Command></LogonCommand>
</Configuration>
"@ | Set-Content $wsb -Encoding UTF8

Start-Process "$env:SystemRoot\System32\WindowsSandbox.exe" -ArgumentList "`"$wsb`""
$guest = Join-Path $OutputDir 'guest.json'
$deadline = (Get-Date).AddMinutes($Minutes)
while (-not (Test-Path $guest) -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
$passed = Test-Path $guest
if ($passed) { Move-Item $guest (Join-Path $OutputDir 'result.json') -Force; Start-Sleep -Seconds 20 }
else { Save-Failure "no result from the sandbox within $Minutes minutes" }
# The sandbox shuts itself down; what is left is the one this script opened (none was open before).
Get-SandboxProcess | Stop-Process -Force -ErrorAction SilentlyContinue
if (-not $passed) { exit 1 }
$failed = @(Get-Content (Join-Path $OutputDir 'result.json') -Raw | ConvertFrom-Json | ForEach-Object { $_ } | Where-Object status -eq 'failed')
exit ([int]($failed.Count -gt 0))
