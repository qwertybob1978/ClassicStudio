<#
.SYNOPSIS
  Runs every automated test of ClassicStudio. A failure never stops the run; a report follows at the end.
.DESCRIPTION
  Stages: preflight, build, format, warnings, unit, deno, cpp, panelspp, smoke, projects, installer, sandbox, report.
  'projects' is the reduced New Project run: one machine profile per platform. 'projects-full' runs every profile; it
  takes days, is not part of 'all', and honours CMS_PROJECT_MATRIX_ONLY to run it a platform at a time.
  'format' checks the C# layout against .editorconfig. 'warnings' rebuilds the IDE and the test project and fails when
  the compiler and analyzer warnings rise above scripts\ci\warning-baseline.txt; -UpdateWarningBaseline rewrites that file.
  Each writes <OutputDir>\<stage>\result.json and its logs; 'report' merges them into report.md and junit.xml.
  Exit code 1 when a stage that ran has a failure. 'skipped' means not covered, never passed.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage build,unit,report
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage warnings -UpdateWarningBaseline
#>
[CmdletBinding()]
param([string[]]$Stage = @('all'), [string]$OutputDir, [switch]$UpdateWarningBaseline)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'common.ps1')
if (-not $OutputDir) { $OutputDir = Join-Path $RepoRoot 'ci-out' }
$Stage = @($Stage | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim().ToLowerInvariant() } | Where-Object { $_ })
$all = @('preflight', 'build', 'format', 'warnings', 'unit', 'deno', 'cpp', 'panelspp', 'smoke', 'projects', 'projects-full', 'installer', 'sandbox', 'report')
if ($Stage -contains 'all') { $Stage = @($all | Where-Object { $_ -ne 'projects-full' }) }
$unknown = @($Stage | Where-Object { $all -notcontains $_ })
if ($unknown) { throw "Unknown stage: $($unknown -join ', '). Known: $($all -join ', ')." }
Import-RunnerEnvironment

$script:current = ''
$script:results = @()
$script:failed = $false

function Add-Result([string]$name, [string]$status, [string]$detail = '', [double]$seconds = 0) {
    $script:results += [pscustomobject]@{ stage = $script:current; name = $name; status = $status; detail = $detail; seconds = [int]$seconds }
    if ($status -eq 'failed') { $script:failed = $true }
    Write-Host ('  {0,-7} {1} {2}' -f $status, $name, $detail)
}

# One command as one result; returns whether it passed.
function Test-Command([string]$name, [string]$file, [string[]]$arguments, [int]$minutes = 60, [string]$directory = $RepoRoot) {
    $log = Join-Path $OutputDir "$($script:current)\$($name -replace '[^\w.-]', '_').log"
    $clock = [Diagnostics.Stopwatch]::StartNew()
    try {
        $code = Invoke-Logged $file $arguments $log $minutes $directory
        if ($code -eq 0) { Add-Result $name 'passed' '' $clock.Elapsed.TotalSeconds; return $true }
        $why = if ($code -eq 124) { "timed out after $minutes minutes" } else { "exit code $code" }
        $lines = @(Get-Content $log | Where-Object { $_ -match 'error|FAIL' } | Select-Object -Last 3)
        Add-Result $name 'failed' (Hide-Personal "$why. $($lines -join ' | ')") $clock.Elapsed.TotalSeconds
    }
    catch { Add-Result $name 'failed' (Hide-Personal $_.Exception.Message) $clock.Elapsed.TotalSeconds }
    return $false
}

# The IDE looks for its tools under <checkout>\.local-tools: a junction to the runner's tools for this run only.
function Connect-Tools {
    $link = Join-Path $RepoRoot '.local-tools'
    if ((Test-Path $RunnerTools) -and -not (Test-Path $link)) {
        New-Item -ItemType Junction -Path $link -Target $RunnerTools | Out-Null
        return $link
    }
}
function Disconnect-Tools([string]$link) {
    # rmdir without /s removes the junction only, never what it points at.
    if ($link) { & cmd.exe /c rmdir "$link" }
}

# Test results of a TRX file as one result each.
function Add-Trx([string]$path, [string]$label) {
    if (-not (Test-Path $path)) { Add-Result $label 'failed' 'the test run wrote no result file (crash or hang)'; return }
    [xml]$trx = Get-Content $path -Raw
    foreach ($test in $trx.TestRun.Results.UnitTestResult) {
        $status = @{ Passed = 'passed'; Failed = 'failed'; NotExecuted = 'skipped' }[[string]$test.outcome]
        if (-not $status) { $status = 'failed' }
        $detail = if ($status -eq 'failed') { Hide-Personal (([string]$test.Output.ErrorInfo.Message) -replace '\s+', ' ') } else { '' }
        if ($detail.Length -gt 600) { $detail = $detail.Substring(0, 600) }
        $seconds = 0; if ($test.duration) { $seconds = [TimeSpan]::Parse($test.duration).TotalSeconds }
        $script:results += [pscustomobject]@{ stage = $script:current; name = [string]$test.testName; status = $status; detail = $detail; seconds = [int]$seconds }
        if ($status -eq 'failed') { $script:failed = $true }
    }
}

# The C# layout rules of .editorconfig, over the folders the coding standard covers.
function Test-Format([string]$folder) {
    $arguments = @('format', 'whitespace', '.', '--folder', '--include', 'src/', 'tests/', 'tools/')
    $log = Join-Path $folder 'format.log'
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $code = Invoke-Logged 'dotnet.exe' ($arguments + '--verify-no-changes') $log 15
    if ($code -eq 0) { Add-Result 'C# layout' 'passed' '' $clock.Elapsed.TotalSeconds; return }
    $files = @(Get-Content $log | ForEach-Object { if ($_ -match '^\s*(.+?)\(\d+,\d+\): (error|warning) ') { $Matches[1].Replace("$RepoRoot\", '') } } | Sort-Object -Unique)
    if ($files) {
        $files | ForEach-Object { Write-Host "    not formatted: $(Hide-Personal $_)" }
        $named = ($files | Select-Object -First 5) -join ', '
        $why = "$($files.Count) C# file(s) do not follow .editorconfig: $named. Fix with: dotnet $($arguments -join ' ')"
    }
    else { $why = "dotnet format ended with exit code $code; see format.log" }
    Add-Result 'C# layout' 'failed' (Hide-Personal $why) $clock.Elapsed.TotalSeconds
}

# Compiler and analyzer warnings of a full rebuild, counted once per file, line, column and code, against the baseline.
function Test-Warnings([string]$folder) {
    $baselineFile = Join-Path $PSScriptRoot 'warning-baseline.txt'
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $seen = New-Object 'Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    $found = @()
    foreach ($project in 'src\ClassicMacIde.App', $testProject) {
        $name = Split-Path $project -Leaf
        $log = Join-Path $folder "$name.log"
        $code = Invoke-Logged 'dotnet.exe' @('build', $project, '-c', 'Release', '--no-incremental', '--nologo', '-v:minimal', '-tl:off', '-nodeReuse:false') $log 30
        if ($code -ne 0) { Add-Result "rebuild $name" 'failed' "exit code $code; see $name.log" $clock.Elapsed.TotalSeconds; return }
        foreach ($line in Get-Content $log -Encoding UTF8) {
            if ($line -notmatch '^\s*(?<file>.+?)\s*(\((?<line>\d+),(?<column>\d+)(,\d+,\d+)?\))?\s*:\s*warning\s+(?<code>[A-Za-z]+\d+)\s*:') { continue }
            $warning = $Matches['code']
            # MSBuild, SDK and package warnings are not the code's.
            if ($warning -match '^(MSB|NU|NETSDK)\d') { continue }
            $file = $Matches['file'].Replace("$RepoRoot\", '')
            $place = "$file($([int]$Matches['line']),$([int]$Matches['column']))"
            if ($seen.Add("$place $warning")) { $found += [pscustomobject]@{ code = $warning; place = $place } }
        }
    }
    Set-Content (Join-Path $folder 'warnings.txt') @($found | ForEach-Object { Hide-Personal "$($_.code) $($_.place)" } | Sort-Object) -Encoding UTF8
    $now = @{}
    foreach ($w in $found) { $now[$w.code] = 1 + $now[$w.code] }
    $total = $found.Count

    if ($UpdateWarningBaseline) {
        $lines = @('# Compiler and analyzer warnings allowed per code. Checked by the warnings stage of run-tests.ps1.',
            '# Rewrite with: run-tests.ps1 -Stage warnings -UpdateWarningBaseline', "total $total")
        $lines += $now.Keys | Sort-Object | ForEach-Object { "$_ $($now[$_])" }
        Set-Content $baselineFile $lines -Encoding ASCII
        Add-Result 'warning ratchet' 'passed' "baseline written: $total warnings" $clock.Elapsed.TotalSeconds
        return
    }
    if (-not (Test-Path $baselineFile)) { Add-Result 'warning ratchet' 'failed' 'scripts\ci\warning-baseline.txt is missing' $clock.Elapsed.TotalSeconds; return }
    $allowed = @{}
    foreach ($line in Get-Content $baselineFile) { if ($line -match '^(\w+)\s+(\d+)\s*$') { $allowed[$Matches[1]] = [int]$Matches[2] } }

    $rose = @($now.Keys | Sort-Object | Where-Object { $now[$_] -gt [int]$allowed[$_] })
    $changes = @($rose | ForEach-Object { "$_ $([int]$allowed[$_]) -> $($now[$_])" })
    if ($total -gt [int]$allowed['total']) { $changes = @("total $([int]$allowed['total']) -> $total") + $changes }
    if ($changes) {
        foreach ($warning in $rose) {
            Write-Host "    $warning $([int]$allowed[$warning]) -> $($now[$warning]); every place of this code:"
            $found | Where-Object code -eq $warning | Sort-Object place | ForEach-Object { Write-Host "      $(Hide-Personal $_.place)" }
        }
        Add-Result 'warning ratchet' 'failed' "warnings rose: $($changes -join ', ')" $clock.Elapsed.TotalSeconds
        return
    }
    $note = "$total warnings, baseline $([int]$allowed['total'])"
    if ($total -lt [int]$allowed['total']) { $note += '; lower it with -UpdateWarningBaseline' }
    Add-Result 'warning ratchet' 'passed' $note $clock.Elapsed.TotalSeconds
}

$python = 'python.exe'
$testProject = 'tests\ClassicMacIde.Core.Tests'
$work = Join-Path $env:TEMP 'cms-ci'

function Invoke-Stage([string]$name, [string]$folder) {
    switch ($name) {
        'build' {
            [void](Test-Command 'solution (Release)' 'dotnet.exe' @('build', 'ClassicMacIde.slnx', '-c', 'Release', '--nologo') 30)
        }
        'format' { Test-Format $folder }
        'warnings' { Test-Warnings $folder }
        'unit' {
            # A missing tool must fail here, not pass silently.
            foreach ($v in 'CMS_REQUIRE_GCC', 'CMS_REQUIRE_BASIC_TOOLS', 'CMS_REQUIRE_CROSS_TOOLS', 'CMS_REQUIRE_RETRO68', 'CMS_REQUIRE_EMULATOR') { Set-Item "env:$v" '1' }
            Remove-Item env:CMS_PROJECT_MATRIX -ErrorAction SilentlyContinue
            [void](Test-Command 'dotnet test' 'dotnet.exe' @('test', $testProject, '-c', 'Release', '--nologo', '--blame-hang-timeout', '30m',
                    '--logger', 'trx;LogFileName=unit.trx', '--logger', 'console;verbosity=normal', '--results-directory', $folder) 180)
            Add-Trx (Join-Path $folder 'unit.trx') 'unit tests'
        }
        'deno' {
            [void](Test-Command 'deno check' 'deno.exe' @('task', 'check') 10)
            [void](Test-Command 'deno test' 'deno.exe' @('task', 'test') 15)
        }
        'cpp' {
            [void](Test-Command 'C++ games: PC tests, C against C++' $python @('platforms\cpp\build.py', 'all', 'test', 'golden', '--work', (Join-Path $work 'cpp-test')) 120)
            [void](Test-Command 'C++ games: DOS build and run' $python @('platforms\cpp\build.py', 'all', 'dos', 'dosrun', '--work', (Join-Path $work 'cpp-dos')) 180)
            [void](Test-Command 'C++ templates and editions' $python @('platforms\cpp\build.py', 'all', 'ide', '--work', (Join-Path $work 'cpp-ide')) 240)
        }
        'panelspp' {
            $root = Join-Path $RepoRoot 'platforms\panelspp'
            $obj = Join-Path $work 'panelspp'
            New-Item -ItemType Directory -Force $obj | Out-Null
            $gxx = Join-Path $env:MINGW_BIN 'g++.exe'
            $gcc = $env:CMS_GCC
            $flags = @('-std=c++98', '-Wall', '-Wextra', '-Werror', '-pedantic', '-Iinclude', '-Itests')
            $sources = @(Get-ChildItem (Join-Path $root 'src\*.cpp') | ForEach-Object { "src\$($_.Name)" })
            $examples = @(Get-ChildItem (Join-Path $root 'examples') -Directory | ForEach-Object { "-Iexamples\$($_.Name)" })
            $builds = @(
                @{ n = 'core'; args = @('tests\test_core.cpp') + $sources },
                @{ n = 'shell'; args = @('tests\test_shell.cpp') },
                @{ n = 'examples'; args = @('-I..\retrolink\include') + $examples + @('tests\test_examples.cpp') + $sources + @("$obj\engine.o", "$obj\link.o") })
            [void](Test-Command 'compile engine.c' $gcc @('-std=c99', '-c', 'examples\spreadsheet\engine.c', '-o', "$obj\engine.o") 5 $root)
            [void](Test-Command 'compile retrolink core.c' $gcc @('-std=c99', '-I..\retrolink\include', '-c', 'examples\retrolink\core.c', '-o', "$obj\link.o") 5 $root)
            foreach ($build in $builds) {
                $exe = Join-Path $obj "$($build.n).exe"
                if (Test-Command "compile $($build.n)" $gxx ($flags + $build.args + @('-o', $exe)) 10 $root) {
                    [void](Test-Command "run $($build.n)" $exe @() 5 $root)
                }
            }
        }
        'smoke' {
            $exe = Join-Path $RepoRoot 'src\ClassicMacIde.App\bin\Release\net10.0-windows\ClassicStudio.exe'
            if (-not (Test-Command 'build the IDE' 'dotnet.exe' @('build', 'src\ClassicMacIde.App', '-c', 'Release', '--nologo') 30)) { return }
            [void](Test-Command 'IDE startup' $exe @('--smoke-test') 10)
            foreach ($project in Get-ChildItem (Join-Path $RepoRoot 'tutorial\samples'), (Join-Path $RepoRoot 'feasibility\samples') -Filter *.cmideproj -Recurse) {
                [void](Test-Command "IDE opens $($project.BaseName)" $exe @('--smoke-test', $project.FullName) 10)
            }
        }
        { $_ -in 'projects', 'projects-full' } {
            $env:CMS_PROJECT_MATRIX_ONE_PROFILE = if ($name -eq 'projects') { '1' } else { '0' }
            $minutes = if ($name -eq 'projects') { 360 } else { 2880 }
            $env:CMS_PROJECT_MATRIX = $folder
            $env:CMS_PROJECT_MATRIX_RUN = '1'
            New-Item -ItemType Directory -Force $folder | Out-Null
            Remove-Item (Join-Path $folder 'projects.json') -Force -ErrorAction SilentlyContinue
            $log = Join-Path $folder 'dotnet-test.log'
            $code = Invoke-Logged 'dotnet.exe' @('test', $testProject, '-c', 'Release', '--nologo', '--filter', 'FullyQualifiedName~ProjectMatrixTests.EveryWizardTemplateCreatesAndBuilds') $log $minutes
            Remove-Item env:CMS_PROJECT_MATRIX, env:CMS_PROJECT_MATRIX_RUN, env:CMS_PROJECT_MATRIX_ONE_PROFILE
            $json = Join-Path $folder 'projects.json'
            if (Test-Path $json) {
                foreach ($r in (Get-Content $json -Raw | ConvertFrom-Json | ForEach-Object { $_ })) {
                    Add-Result "$($r.Platform) $($r.Profile) $($r.Template)" $r.Status (Hide-Personal ([string]$r.Detail)) $r.Seconds
                }
            }
            if ($code -ne 0 -and -not ($script:results | Where-Object status -eq 'failed')) { Add-Result 'project matrix' 'failed' "the run ended with exit code $code" }
        }
        'installer' {
            $dist = Join-Path $folder 'dist'
            $build = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', 'build-installer.ps1', '-OutputDir', $dist)
            [void](Test-Command 'installer' 'powershell.exe' $build 30)
            [void](Test-Command 'self-contained installer' 'powershell.exe' ($build + '-SelfContained') 30)
        }
        'sandbox' {
            $code = Invoke-Logged 'powershell.exe' @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'sandbox-test.ps1'),
                '-InstallerDir', (Join-Path $OutputDir 'installer\dist'), '-OutputDir', $folder) (Join-Path $folder 'sandbox.log') 40
            $json = Join-Path $folder 'result.json'
            if (Test-Path $json) { foreach ($r in (Get-Content $json -Raw | ConvertFrom-Json | ForEach-Object { $_ })) { Add-Result $r.name $r.status $r.detail $r.seconds } }
            else { Add-Result 'sandbox' 'failed' "exit code $code without a result" }
        }
    }
}

function Write-Report {
    $merged = @()
    foreach ($name in $all) {
        # A stage that ran in parts (the full run, one platform each) has one result file per part.
        foreach ($json in Get-ChildItem (Join-Path $OutputDir $name) -Recurse -Filter result.json -ErrorAction SilentlyContinue) {
            $merged += @(Get-Content $json.FullName -Raw | ConvertFrom-Json | ForEach-Object { $_ })
        }
    }
    $count = { param($items, $status) @($items | Where-Object status -eq $status).Count }
    $lines = @('# ClassicStudio test report', '', "Commit $(& git -C $RepoRoot rev-parse --short HEAD), $(Get-Date -Format s).", '',
        '| Stage | Passed | Failed | Skipped |', '|---|---|---|---|')
    foreach ($name in $all | Where-Object { $_ -ne 'report' }) {
        $items = @($merged | Where-Object stage -eq $name)
        if ($items) { $lines += "| $name | $(& $count $items 'passed') | $(& $count $items 'failed') | $(& $count $items 'skipped') |" }
        else { $lines += "| $name | did not run | | |" }
    }
    $lines += "| **total** | **$(& $count $merged 'passed')** | **$(& $count $merged 'failed')** | **$(& $count $merged 'skipped')** |"
    foreach ($section in @(@('failed', 'Failures'), @('skipped', 'Skipped: not covered by this run'))) {
        $items = @($merged | Where-Object status -eq $section[0])
        if (-not $items) { continue }
        $lines += '', "## $($section[1])", '', '| Stage | Test | Detail |', '|---|---|---|'
        $lines += $items | ForEach-Object { "| $($_.stage) | $($_.name -replace '\|', '/') | $(([string]$_.detail) -replace '\s+', ' ' -replace '\|', '/') |" }
    }
    Set-Content (Join-Path $OutputDir 'report.md') $lines -Encoding UTF8

    $xml = New-Object Text.StringBuilder '<testsuites>'
    foreach ($group in $merged | Group-Object stage) {
        [void]$xml.Append("<testsuite name=`"$($group.Name)`" tests=`"$($group.Count)`">")
        foreach ($r in $group.Group) {
            $esc = { param($t) [Security.SecurityElement]::Escape((([string]$t) -replace '[^\u0009\u0020-\uD7FF]', ' ')) }
            [void]$xml.Append("<testcase classname=`"$($group.Name)`" name=`"$(& $esc $r.name)`" time=`"$($r.seconds)`">")
            if ($r.status -eq 'failed') { [void]$xml.Append("<failure message=`"$(& $esc $r.detail)`"/>") }
            if ($r.status -eq 'skipped') { [void]$xml.Append("<skipped message=`"$(& $esc $r.detail)`"/>") }
            [void]$xml.Append('</testcase>')
        }
        [void]$xml.Append('</testsuite>')
    }
    [void]$xml.Append('</testsuites>')
    Set-Content (Join-Path $OutputDir 'junit.xml') $xml.ToString() -Encoding UTF8
    $lines | Select-Object -First 20 | Write-Host
    Write-Host "Report: $(Join-Path $OutputDir 'report.md')"
    if (@($merged | Where-Object status -eq 'failed')) { $script:failed = $true }
}

New-Item -ItemType Directory -Force $OutputDir | Out-Null
$link = Connect-Tools
try {
    foreach ($name in $Stage) {
        if ($name -eq 'report') { Write-Report; continue }
        Write-Host "==> $name"
        $script:current = $name
        $script:results = @()
        $folder = Join-Path $OutputDir $name
        if ($name -eq 'projects-full' -and $env:CMS_PROJECT_MATRIX_ONLY) {
            $folder = Join-Path $folder ($env:CMS_PROJECT_MATRIX_ONLY -replace '[^\w.-]', '_')
        }
        New-Item -ItemType Directory -Force $folder | Out-Null
        Remove-Item (Join-Path $folder 'result.json') -Force -ErrorAction SilentlyContinue
        if ($name -eq 'preflight') {
            [void](Invoke-Logged 'powershell.exe' @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'preflight.ps1'), '-OutputDir', $folder) (Join-Path $folder 'preflight.log') 15)
            if (-not (Test-Path (Join-Path $folder 'result.json'))) { Add-Result 'preflight' 'failed' 'the preflight did not finish' }
            else {
                Get-Content (Join-Path $folder 'preflight.log') | Write-Host
                if (Get-Content (Join-Path $folder 'result.json') -Raw | ConvertFrom-Json | ForEach-Object { $_ } | Where-Object status -eq 'failed') { $script:failed = $true }
                continue
            }
        }
        else {
            try { Invoke-Stage $name $folder }
            catch { Add-Result "stage $name" 'failed' (Hide-Personal $_.Exception.Message) }
        }
        # Sandbox writes guest results itself; they are rewritten here with the stage's other results.
        ConvertTo-Json -InputObject @($script:results) | Set-Content (Join-Path $folder 'result.json') -Encoding UTF8
    }
}
finally { Disconnect-Tools $link }
exit ([int]$script:failed)
