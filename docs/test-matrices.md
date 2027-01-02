# Test matrices

ClassicMacStudio uses several matrices for different questions. A project snapshot checks generated files; a build-plan
snapshot checks the commands the IDE will run; the New Project matrix invokes those commands for real. Emulator and
hardware evidence is tracked separately in the [compatibility matrix](compatibility-matrix.md).

The planned IDE validators cover editing an open project, saving and reopening it, updating dependent panes,
and building with the edited asset. See the [IDE project validator plan](ide-validators.md).

## Matrix overview

| Matrix | Combinations | What it proves | Main entry point |
|---|---|---|---|
| Project output snapshots | Wizard templates and target profiles, grouped by identical generated output | New Project still writes the recorded workspace and file contents | `ProjectSnapshotTests` |
| Raw project snapshots | Selected or full template/profile combinations on one host | Generated files remain byte-for-byte identical, including line endings | `ProjectSnapshotTests` with `CMS_RAW_SNAPSHOT` |
| Build-plan snapshots | One profile represented by each project snapshot record | The generated copy steps, files, tool arguments, environment and output paths stay the same | `BuildPlanSnapshotTests` |
| Native New Project matrix | Every template for every selected platform/profile | The project can be created and its configured native build can complete | `ProjectMatrixTests.EveryWizardTemplateCreatesAndBuilds` |
| Compatibility evidence | Platform-specific builds, emulator runs and hardware observations | The scope and limits of evidence for actual target behavior | [compatibility matrix](compatibility-matrix.md) |

All automated matrix tests live in `tests/ClassicMacIde.Core.Tests`. The platform catalog supplies each combination;
the committed project records under `Snapshots/projects/` record the template/profile inventory used by the snapshot
and native build checks.

## Project output snapshots

`ProjectSnapshotTests.NewProjectsAreUnchanged` creates projects through the same workspace creation APIs used by the
New Project wizard. The default run samples one profile for each group of profiles whose files have the same digest;
it also checks that the current offered template/profile inventory matches the record. Set
`CMS_SNAPSHOT_FULL=1` to generate and compare every profile. This is a generation check and does not invoke compilers.

The normal digest comparison ignores line-ending differences and replaces a profile id embedded in a generated file.
To inspect per-file digests, set `CMS_SNAPSHOT_DETAILS` to a writable directory. To deliberately change the recorded
output, set `CMS_UPDATE_SNAPSHOTS=1`, then review the changes under `tests/ClassicMacIde.Core.Tests/Snapshots/projects/`.
Only update records when the generated change is intended.

For host-specific byte comparisons, set `CMS_RAW_SNAPSHOT` to a writable directory. Each platform gets a local
`<platform>.raw.txt` record. The first run writes a baseline; later runs compare it. Raw records include exact bytes,
so capture and compare them on the same host and checkout newline convention. The full raw run uses the full profile
inventory as well as `CMS_SNAPSHOT_FULL=1`.

Example for a full raw comparison on the current checkout:

```powershell
$env:CMS_SNAPSHOT_FULL = '1'
$env:CMS_RAW_SNAPSHOT = "$PWD/build/matrix-raw"
dotnet test tests/ClassicMacIde.Core.Tests/ClassicMacIde.Core.Tests.csproj --no-build --filter 'FullyQualifiedName~ProjectSnapshotTests.NewProjectsAreUnchanged'
```

## Build-plan snapshots

`BuildPlanSnapshotTests.BuildPlansAreUnchanged` creates one probe project for a profile represented by each snapshot
record and serializes the plan: staged copies, generated files, commands and arguments, environment additions, working
directories, output and run paths, and missing-tool information. It does not execute the plan. Macintosh and DOS C
projects use separate build paths and are not covered by this test.

Set `CMS_PLAN_SNAPSHOT` to a writable folder and run the test once before and once after a refactor, on the same host
and toolchain installation. A missing platform record is written; an existing one is compared. The records contain
machine-local tool paths and should stay under `build/`, not be committed.

```powershell
$env:CMS_PLAN_SNAPSHOT = "$PWD/build/matrix-plans"
dotnet test tests/ClassicMacIde.Core.Tests/ClassicMacIde.Core.Tests.csproj --no-build --filter 'FullyQualifiedName~BuildPlanSnapshotTests.BuildPlansAreUnchanged'
```

## Native New Project matrix

`ProjectMatrixTests.EveryWizardTemplateCreatesAndBuilds` filters the full project catalog by platform and then, for
each selected template/profile, creates a temporary workspace and invokes the IDE's native build path. A template
failure is recorded and the remaining combinations continue. Each result is written to `projects.json` immediately,
so an interrupted run retains completed cases. At the end, any `failed` result makes the test fail. `skipped` means
the combination was intentionally not built, for example because the platform cannot create projects for it, the
profile is unavailable, or a required toolchain is missing; it is not a pass.

The full CI matrix runs one process per platform and covers every offered profile and template. It is intentionally
separate from routine unit tests: the full run takes days and requires platform toolchains. The scheduled/manual CI
job is `projects-full` in `.gitlab-ci.yml`. For local verification, build the test project first, then run one platform:

```powershell
dotnet build tests/ClassicMacIde.Core.Tests/ClassicMacIde.Core.Tests.csproj
$env:CMS_PROJECT_MATRIX = "$PWD/build/project-matrix/c64"
$env:CMS_PROJECT_MATRIX_ONLY = 'c64'
dotnet test tests/ClassicMacIde.Core.Tests/ClassicMacIde.Core.Tests.csproj --no-build --filter 'FullyQualifiedName~ProjectMatrixTests.EveryWizardTemplateCreatesAndBuilds'
```

Use a distinct report directory per platform process. Do not enable `CMS_PROJECT_MATRIX_RUN` for a compile-only run;
setting it to `1` also attempts the supported emulator launch/first-frame check. Other useful filters are:

| Variable | Effect |
|---|---|
| `CMS_PROJECT_MATRIX_ONLY` | Comma-separated platform ids or `platform/profile` pairs |
| `CMS_PROJECT_MATRIX_ONE_PROFILE=1` | Select the profile offering the most templates per platform; a reduced smoke matrix |
| `CMS_PROJECT_MATRIX_GAMES=1` | Include game templates only |
| `CMS_PROJECT_MATRIX_TEMPLATES` | Comma-separated template ids |
| `CMS_PROJECT_MATRIX_INVENTORY=1` | Write the selected combinations as `skipped` without building |
| `CMS_PROJECT_MATRIX_SKIP_PASSED` | Semicolon-separated earlier `projects.json` paths; omit only combinations previously marked `passed` |
| `CMS_PROJECT_MATRIX_CAPTURES` | Optional directory for verified VICE captures when launch checks are enabled |

`CMS_PROJECT_MATRIX` is required and names the report directory. Each JSON row records platform, profile, template,
status, detail, elapsed seconds, and build/start evidence. Preserve the report even for failed runs so the reason and
the complete set of attempted combinations remain visible. A `completed.txt` marker is written by the CI wrapper
only after the test process succeeds.

## Interpreting results

These matrices answer different questions and should not be substituted for one another:

- A matching normalized snapshot shows generated project output did not change under its normalization rules.
- A matching raw snapshot shows generated bytes did not change on that host.
- A matching build-plan snapshot shows the plan did not change; it does not prove a compiler accepted it.
- A passing native matrix row shows the native build completed for that combination. It does not prove the program
  boots, works interactively, or runs on physical hardware.
- Emulator and hardware claims belong in the platform's compatibility evidence, with the exact environment and
  remaining coverage gaps recorded there.

When a broad matrix fails, inspect the row's platform/profile/template and detail first. Check the same combination
against the pre-change baseline before attributing an existing toolchain or capacity failure to a code change.
