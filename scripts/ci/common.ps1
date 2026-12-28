# Shared by the CI scripts (dot-sourced). Windows PowerShell 5.1.

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$RunnerRoot = if ($env:CLASSICSTUDIO_RUNNER_ROOT) { $env:CLASSICSTUDIO_RUNNER_ROOT } else { 'C:\ClassicStudioRunner' }
$RunnerTools = Join-Path $RunnerRoot 'tools'
$RunnerRoms = Join-Path $RunnerRoot 'roms'
$RunnerData = Join-Path $RunnerRoot 'data'

# Setting id (Tools > Options), environment variable, the executable the variable names ('' for a folder),
# and whether the CI run needs it ($false: tests that use it are reported as not covered).
$ToolTable = @(
    @('watcom', 'WATCOM', '', $true), @('freertos', 'FREERTOS_KERNEL', '', $true), @('dosbox-x', 'DOSBOX_X', 'dosbox-x.exe', $true),
    @('dosbox', 'DOSBOX', 'DOSBox.exe', $true), @('pcem', 'PCEM', 'PCem.exe', $false), @('86box', 'BOX86', '86Box.exe', $false),
    @('cc65', 'CC65_HOME', '', $true), @('vice', 'VICE_HOME', '', $true), @('z88dk', 'Z88DK_HOME', '', $true),
    @('applewin', 'APPLEWIN', 'AppleWin.exe', $true), @('applecommander', 'APPLECOMMANDER', 'ac.exe', $true),
    @('atari-gcc', 'ATARI_GCC_HOME', '', $true), @('hatari', 'HATARI', 'hatari.exe', $true),
    @('altirra', 'ALTIRRA', 'Altirra64.exe', $true), @('fuse', 'FUSE', 'fuse.exe', $true),
    @('openmsx', 'OPENMSX', 'openmsx.exe', $true), @('mesen', 'MESEN', 'Mesen.exe', $true),
    @('retroarch', 'RETROARCH', 'retroarch.exe', $true), @('sgdk', 'SGDK_HOME', '', $true), @('java', 'JAVA_HOME', '', $true),
    @('blastem', 'BLASTEM', 'blastem.exe', $true), @('gbdk', 'GBDK_HOME', '', $true), @('sameboy', 'SAMEBOY', 'sameboy.exe', $true),
    @('caprice32', 'CAPRICE32', 'cap32.exe', $true), @('mame', 'MAME', 'mame.exe', $true), @('arcem', 'ARCEM', 'ArcEm.exe', $true),
    @('rpcemu', 'RPCEMU', 'RPCEmu-Interpreter.exe', $true), @('winuae', 'WINUAE', 'WinUAE64.exe', $true),
    @('minivmac', 'MINIVMAC_DIR', '', $true), @('basilisk', 'BASILISK_DIR', '', $false), @('ffmpeg', 'FFMPEG', 'bin\ffmpeg.exe', $false),
    @('doxygen', 'DOXYGEN_PATH', 'doxygen.exe', $false), @('puae', 'PUAE', 'puae_libretro.dll', $false),
    @('b-em', 'B_EM', 'b-em.exe', $false), @('trs80gp', 'TRS80GP', 'trs80gp.exe', $false)
)

# Folder under <RunnerRoot>\roms, setting id, environment variable. The files are the runner owner's own copies.
$RomTable = @(
    @('amiga', 'amiga-files', 'AMIGA_FOREVER_FILES'), @('mac', 'mac-roms', 'MAC_IMAGES_DIR'),
    @('pcem', 'pcem-roms', 'PCEM_ROMS'), @('mame', 'mame-roms', 'MAME_ROMS'), @('cpm128', 'cpm128', 'CPM128_SYSTEM_DISK'),
    @('arclibre', 'arcem-rom', 'ARCHIMEDES_ROM'), @('dos-boot', 'dos-boot', 'CLASSICSTUDIO_DOS_BOOT'),
    @('msxdos', 'msxdos', 'MSXDOS_FILES'), @('atari-tos', 'atari-tos', 'ATARI_TOS')
)

function Get-WslDistro { if ($env:WSL_DISTRO) { $env:WSL_DISTRO } else { 'Ubuntu' } }

function Read-ToolPaths {
    $file = Join-Path $RunnerData 'settings.json'
    $paths = @{}
    if (Test-Path $file) {
        $settings = Get-Content $file -Raw | ConvertFrom-Json
        if ($settings.ToolPaths) { foreach ($p in $settings.ToolPaths.PSObject.Properties) { $paths[$p.Name] = $p.Value } }
    }
    return $paths
}

# Sets, for this process, what the IDE, the tests and the build scripts read.
function Import-RunnerEnvironment {
    $env:CLASSICSTUDIO_DATA_DIR = $RunnerData
    $env:CLASSICSTUDIO_NO_START_WIZARD = '1'
    $env:MINGW_BIN = 'C:\msys64\mingw64\bin'
    $env:CMS_GCC = 'C:\msys64\mingw64\bin\gcc.exe'
    # In front: Git ships its own mingw64 folder, whose libraries break this gcc.
    $env:PATH = "$($env:MINGW_BIN);$($env:PATH)"
    $paths = Read-ToolPaths
    foreach ($tool in $ToolTable) {
        $id, $variable, $exe = $tool[0], $tool[1], $tool[2]
        if (-not $paths.ContainsKey($id)) { continue }
        $value = if ($exe) { Join-Path $paths[$id] $exe } else { $paths[$id] }
        if (Test-Path $value) { Set-Item "env:$variable" $value }
    }
    foreach ($rom in $RomTable) {
        $folder = Join-Path $RunnerRoms $rom[0]
        if ((Test-Path $folder) -and (Get-ChildItem $folder -Recurse -File | Select-Object -First 1)) { Set-Item "env:$($rom[2])" $folder }
    }
    # Compilers inside WSL: the tests want Linux paths without ~.
    if (Get-Command wsl.exe -ErrorAction SilentlyContinue) {
        $linuxHome = (& wsl.exe -d (Get-WslDistro) -- bash -c 'echo $HOME' 2>$null | Select-Object -First 1)
        if ($linuxHome) {
            $env:RISCOS_GCC = "$linuxHome/riscos-apcs26"
            $env:AMIGA_GCC_PREFIX = "$linuxHome/amiga/opt"
            $env:RETRO68_TOOLCHAIN = "$linuxHome/retro68-build/toolchain"
        }
    }
}

# Runs a program with its output in a log file and a time limit; returns the exit code (124 on a time-out).
# Only the process tree started here is ever stopped.
function Invoke-Logged([string]$file, [string[]]$arguments, [string]$log, [int]$minutes = 60, [string]$directory = $RepoRoot) {
    New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
    $quoted = @($arguments | ForEach-Object { if ($_ -match '[\s;&()]') { '"' + $_ + '"' } else { $_ } })
    $start = @{ FilePath = $file; WorkingDirectory = $directory; NoNewWindow = $true; PassThru = $true
        RedirectStandardOutput = $log; RedirectStandardError = "$log.err" }
    if ($quoted.Count) { $start.ArgumentList = $quoted }
    $process = Start-Process @start
    $null = $process.Handle   # without this, 5.1 loses the exit code
    $code = 124
    if ($process.WaitForExit($minutes * 60000)) { $process.WaitForExit(); $code = $process.ExitCode }
    else { & taskkill.exe /T /F /PID $process.Id | Out-Null }
    if (Test-Path "$log.err") { Get-Content "$log.err" | Add-Content $log; Remove-Item "$log.err" -Force }
    return $code
}

# Removes the user's profile path and name from text meant to be passed on.
function Hide-Personal([string]$text) {
    if ($env:USERPROFILE) { $text = $text.Replace($env:USERPROFILE, '%USERPROFILE%') }
    if ($env:USERNAME -and $env:USERNAME.Length -gt 2) { $text = $text -replace [regex]::Escape($env:USERNAME), '<user>' }
    return $text
}
