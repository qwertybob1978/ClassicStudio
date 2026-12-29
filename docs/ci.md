# Continuous integration on GitLab

[.gitlab-ci.yml](../.gitlab-ci.yml) runs all automated tests on a Windows 11 runner named `ClassicStudio`.
The machine is set up once; jobs install nothing.

## Set up the runner

Needed: Windows 11 Pro or Enterprise (for Windows Sandbox), virtualisation enabled in the firmware, about 60 GB free,
and an account that stays signed in.

1. In GitLab: *Settings > CI/CD > Runners > New project runner*. Give it the tag `ClassicStudio` and a maximum job
   timeout of at least 7 hours (2 days for the full New Project run). Copy the authentication token.
2. Put your own ROMs and system disks in one folder, in these subfolders: `amiga` (the Amiga Files folder, with
   `Shared\`), `mac`, `pcem`, `mame`, `cpm128`, `arclibre`, `dos-boot`, `msxdos`, `atari-tos`. Nothing is downloaded
   for them, and they never go into the repository or into job artifacts.
3. Clone the repository on the machine and run, elevated:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\ci\setup-runner.ps1 -RomSource E:\my-roms -GitLabUrl https://gitlab.com
   ```

   Restart when it asks, then run it again. The tool installer asks you to type `I AGREE`. The first run takes hours,
   mostly for the three compilers built inside WSL.

The runner is started by a task at sign-in, not as a service: a service has no desktop, so the IDE, the emulators,
WSL and Windows Sandbox would not work. For unattended restarts, enable automatic sign-in for that account.

## Check the runner

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ci\preflight.ps1
```

It changes nothing and writes `ci-out\preflight\preflight.md`, without your user name, to pass on. `FAIL` means
something required is missing; `warn` means some tests are not covered.

## What runs

| Job | Stages of [run-tests.ps1](../scripts/ci/run-tests.ps1) | Covers |
|---|---|---|
| `preflight` | preflight | the runner itself |
| `standard` | format, warnings | the C# layout rules and the warning ratchet (see below) |
| `unit` | build, unit, deno | the solution, the .NET tests (missing tools count as failures), the Deno tests |
| `cpp` | cpp, panelspp | the C++ games on the PC, against the C games, built and run under DOS, and the PanelsPP tests |
| `ide` | smoke, projects | IDE start and sample projects; the **reduced** New Project run |
| `projects-full` | projects-full | the **full** New Project run, one job per platform; only by hand or on schedule |
| `installer` | installer, sandbox | both installers; install, start and uninstall in a fresh Windows Sandbox |
| `report` | report | `report.md` and a JUnit file GitLab shows with the pipeline |

## Format check and warning ratchet

`format` runs `dotnet format whitespace . --folder --include src/ tests/ tools/ --verify-no-changes` and names the
files that do not follow `.editorconfig`.

`warnings` rebuilds `src/ClassicMacIde.App` and the test project (Release, not incremental) and counts the compiler and
analyzer warnings once per file, line, column and code. It fails when the total or the count of any code is above
[warning-baseline.txt](../scripts/ci/warning-baseline.txt), and prints the codes that rose with their places.
After removing warnings, or after an SDK update that changes the analyzers, rewrite the baseline and commit it:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage warnings -UpdateWarningBaseline
```

## Reduced and full New Project runs

Both create every New Project template, build it and, where the IDE has an emulator, start it.

| Run | Covers | Size (December 2026) | When |
|---|---|---|---|
| Reduced, stage `projects` | one machine profile per platform: the one that offers the most templates | about 1,400 combinations | every pipeline |
| Full, stage `projects-full` | every profile of every platform | about 48,500 combinations, several days | by hand, or on a schedule |

The reduced run finds a template that no longer builds on a platform. It does not find a fault that shows on one
machine model only, so run the full one before a release. In GitLab, open a pipeline started from **Build > Pipelines >
New pipeline** (or a scheduled one) and start the `projects-full` jobs you want. For a schedule that runs all of them,
add the variable `CMS_FULL_MATRIX` with the value `1`. The runner does one job at a time, so other pipelines wait while
the full run is busy.

To resume an interrupted run, set `CMS_PROJECT_MATRIX_SKIP_PASSED` to the `projects.json` of the earlier run (several
files are separated by semicolons). What passed there is left out. Use it only when the code of those platforms has not
changed since.

A failure never stops the run. **Skipped means not covered, not passed**; the report lists each with its reason.

What the run does not prove: a template counts as started when its emulator is still running after eight seconds;
nobody looks at the screen. Mouse and keyboard behaviour in the IDE is only covered as far as its `--smoke-test` goes.

The same run works by hand:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1                  # everything except projects-full
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage projects,report        # reduced
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage projects-full,report   # full, takes days
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage smoke,report
```

To check a few templates only, set `CMS_PROJECT_MATRIX_ONLY` (for example `c64,amiga/amiga-500`) before the
`projects` or `projects-full` stage.
