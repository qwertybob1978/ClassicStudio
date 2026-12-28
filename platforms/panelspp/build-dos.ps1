#requires -version 5.1
<#
  Builds the PanelsPP examples into the DOS desktop (DWM.EXE) with Open Watcom; they are in its Start menu. In real
  mode the desktop and all ten do not fit in the memory of DOS together, so there are three desktops: basics\build,
  tools\build (File Manager and Control Panel), music\build (Tune Deck and Tracker) and sheet\build. With -Cpu 386 (protected mode) there is one: all\build.

      platforms\panelspp\build-dos.ps1 -OutputDirectory <folder outside the repository> [-Display hercules|cga640] [-Cpu ...]
#>
param(
    [Parameter(Mandatory = $true)][string] $OutputDirectory,
    [ValidateSet('hercules', 'cga640')][string] $Display = 'hercules',
    [ValidateSet('', '8086', 'v20', '286', '386')][string] $Cpu = ''
)
$ErrorActionPreference = 'Stop'

$examples = Join-Path $PSScriptRoot 'examples'
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
# id|Title|folder|icon
$basics = @(
    'stopwatch|Stopwatch|stopwatch|clock', 'temperature|Temperature|temperature|app', 'calculator|Calculator|calculator|calc',
    'clock|Clock|clock|clock', 'tasks|Task list|tasks|app', 'mixer|Colour mixer|mixer|app', 'taskman|Task Manager|taskman|taskman')
$tools = @('files|File Manager|files|files', 'control|Control Panel|control|control', 'link|RetroLink|retrolink|retrolink')
$music = @('deck|Tune Deck|deck|deck', 'tracker|Tracker|tracker|tracker')
$sheet = @('sheet|Spreadsheet|spreadsheet|app')
$sets = if ($Cpu -eq '386') { @{ all = $basics + $tools + $music + $sheet } } else { [ordered]@{ basics = $basics; tools = $tools; music = $music; sheet = $sheet } }
$icons = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\dos\desktop\icons\icons.txt') |
    Where-Object { $_ -match '^[a-z]' } | ForEach-Object { ($_ -split '\s+')[0] })
foreach ($set in $sets.Keys) {
    $folderOfSet = Join-Path $OutputDirectory $set
    New-Item -ItemType Directory -Force -Path $folderOfSet | Out-Null
    $lines = foreach ($program in $sets[$set]) {
        $id, $title, $folder, $icon = $program.Split('|')
        if ($icons -notcontains $icon) { $icon = 'app' }
        "$id|$title|cpp|$(Join-Path $examples $folder)|||$icon"
    }
    Set-Content -LiteralPath (Join-Path $folderOfSet 'apps.cfg') -Value $lines -Encoding ASCII
    & (Join-Path $PSScriptRoot '..\dos\desktop\build-desktop.ps1') -ProjectDirectory $folderOfSet -Display $Display -Cpu $Cpu
}
