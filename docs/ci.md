# Continuous integration on GitLab

[.gitlab-ci.yml](../.gitlab-ci.yml) runs all automated tests on a Windows 11 runner named `ClassicStudio`.
The machine is set up once; jobs install nothing.

## Set up the runner

Needed: Windows 11 Pro or Enterprise (for Windows Sandbox), virtualisation enabled in the firmware, about 60 GB free,
and an account that stays signed in.

1. In GitLab: *Settings > CI/CD > Runners > New project runner*. Give it the tag `ClassicStudio` and a maximum job
   timeout of at least 7 hours. Copy the authentication token.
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
| `unit` | build, unit, deno | the solution, the .NET tests (missing tools count as failures), the Deno tests |
| `cpp` | cpp, panelspp | the C++ games on the PC, against the C games, built and run under DOS, and the PanelsPP tests |
| `ide` | smoke, projects | IDE start and sample projects; every New Project template created, built and started |
| `installer` | installer, sandbox | both installers; install, start and uninstall in a fresh Windows Sandbox |
| `report` | report | `report.md` and a JUnit file GitLab shows with the pipeline |

A failure never stops the run. **Skipped means not covered, not passed**; the report lists each with its reason.

What the run does not prove: a template counts as started when its emulator is still running after eight seconds;
nobody looks at the screen. Mouse and keyboard behaviour in the IDE is only covered as far as its `--smoke-test` goes.

The same run works by hand:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1                  # everything
powershell -ExecutionPolicy Bypass -File scripts\ci\run-tests.ps1 -Stage smoke,report
```

To check a few templates only, set `CMS_PROJECT_MATRIX_ONLY` (for example `c64,amiga/amiga-500`) before the
`projects` stage.
