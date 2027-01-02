# Runs inside Windows Sandbox (started by sandbox-test.ps1): install, start the IDE's own check, uninstall, report.
$out = 'C:\ci\out'
$results = @()
function Step([string]$name, [scriptblock]$body) {
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $status = 'passed'
    try { $detail = [string](& $body) } catch { $status = 'failed'; $detail = $_.Exception.Message }
    $script:results += [pscustomobject]@{ stage = 'sandbox'; name = $name; status = $status; detail = $detail; seconds = [int]$clock.Elapsed.TotalSeconds }
}
function Run([string]$file, [string[]]$arguments, [int]$minutes) {
    $start = @{ FilePath = $file; PassThru = $true }
    if ($arguments) { $start.ArgumentList = $arguments }
    $p = Start-Process @start
    $null = $p.Handle
    if (-not $p.WaitForExit($minutes * 60000)) { $p.Kill(); throw "did not finish in $minutes minutes" }
    if ($p.ExitCode -ne 0) { throw "exit code $($p.ExitCode)" }
}
$app = Join-Path $env:LOCALAPPDATA 'Programs\ClassicStudio'
Step 'install' {
    $setup = Get-ChildItem 'C:\ci\in' -Filter '*self-contained-setup.exe' | Select-Object -First 1
    if (-not $setup) { throw 'no self-contained installer' }
    Run $setup.FullName @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/CURRENTUSER', "/LOG=$out\install.log") 10
    if (-not (Test-Path (Join-Path $app 'ClassicStudio.exe'))) { throw 'ClassicStudio.exe was not installed' }
    $setup.Name
}
Step 'installed IDE starts (--smoke-test)' {
    $env:CLASSICSTUDIO_DATA_DIR = "$env:TEMP\cs-data"
    Run (Join-Path $app 'ClassicStudio.exe') @('--smoke-test') 30
    'exit code 0'
}
# A failed check keeps its log: without it the host only sees the exit code.
Get-ChildItem "$env:TEMP\cms-smoke-*\smoke-test.log" -ErrorAction SilentlyContinue | Copy-Item -Destination "$out\smoke-test.log" -Force
Step 'uninstall' {
    Run (Join-Path $app 'unins000.exe') @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART') 5
    Start-Sleep -Seconds 5
    if (Test-Path (Join-Path $app 'ClassicStudio.exe')) { throw 'ClassicStudio.exe is still there' }
    'removed'
}
# Written under another name and renamed, so the host never reads half a file.
ConvertTo-Json -InputObject $results | Set-Content "$out\guest.tmp" -Encoding UTF8
Move-Item "$out\guest.tmp" "$out\guest.json" -Force
shutdown.exe /s /t 5
