# IDE project validators

This plan defines a validator suite for editing projects in ClassicStudio. For each workspace it runs, the report should
show which editors apply, whether they load the project's assets, whether a real edit persists, which previews or
dependent editors update, and whether the project builds and uses the edited value. Full platform and hardware
coverage remains the responsibility of the [test matrices](test-matrices.md) and [compatibility evidence](compatibility-matrix.md).

## Coverage and fixtures

Run the same validator against representative New Project workspaces and, in an opt-in mode, against a supplied
`.cmideproj` copied into a scratch directory. Report direct evidence for the workspace tested. For the template
catalog, record which representative covers each combination of project kind, editor behavior and export path.
Label untested variations as covered by a representative only when those paths match. An editor or backend with
no representative is a coverage gap.

| Workspace family | What to sample |
|---|---|
| Graphical games | A tile and level game, plus a native 1-bit edition where the asset encoding or preview path differs. Include sprite animation and palette usage where available. |
| Specialized game editors | Real projects that consume rules, entities, terrain, tracks, scenes, hex maps, meshes, generated levels or strategy data. Choose additional games until each distinct workflow has a case. |
| Form applications | A Toolbox designer project and a representative of each distinct form generation path, such as LVGL. Include a flow graph in a project that uses one. |
| Source applications | A real source-only starter to check text editing, save, reopen and build, plus a source application that consumes an editable asset if its path differs. |
| Sound projects | A tracker or music workspace with an actual playback or export consumer. Sample another backend only when its encoding or asset-to-build path differs. |
| Existing workspaces | A curated older layout and cases with an optional asset missing or an editor hidden by project preferences. |

Use the production wizard workspace creators and checked-in fixtures. Key each scenario by template or fixture, platform,
profile and editor ID. Pin the expected editor set for each representative, including panes reachable from the window
menu and panes that should be absent. Compare it with both `EditorLayouts.Resolve` and the actual IDE. Check the
scenario catalog against `EditorIds.All` and also include the Code editor, which sits outside that registry. Adding a
new editor or edit-to-build path requires a scenario or an explicit coverage gap. On an arbitrary supplied project,
inventory every applicable editor and report fixtures or assertions still needed for that project.

## Test plan

Run each editor scenario in a fresh copy. Choose an asymmetric, legal edit whose effect is easy to recognize. Test
one asset or linked change per scenario so a failure names the affected workflow.

| Stage | Pass condition |
|---|---|
| Load | Open the project and open the asset through the normal Project tree or editor command. The expected pane shows a known value from the fixture, and read-only navigation does not mark the asset dirty. |
| Edit | Use the same command or input handler as the visible control. Assert the exact new field, point, pixel or note in the editor and that the expected workspace item is dirty. Exercise undo and redo where the editor offers them. |
| Propagation | Keep the consumer pane initialized with the original asset. After the edit, wait for the documented trigger, such as live refresh, Apply, Save or view activation. Assert that the target region or displayed value changes and an unrelated reference stays the same. For live updates, observe the existing pane without reopening the project or forcing a refresh. |
| Save and reopen | Use workspace Save or the editor's own Save where required. Check the parsed on-disk value, then open a fresh window and verify the same value in the editor and consumer. Check an untouched asset to catch accidental rewrites. Include a first-edit case for editors that create a file on save. |
| Export and build | Build an untouched copy on the same toolchain first. Build the edited copy through the IDE path from clean outputs, including any documented Export or Apply step. Assert the changed field in the generated input that the compiler or packager actually consumes, then require a successful build and a fresh artifact. For source-only cases, assert the changed source input. |
| Run | For representative cases with a host game or guest harness, assert the changed value at runtime using a known screen region, script result, or observable state. Record whether the host build or the freshly built guest artifact ran. An emulator process starting only establishes process launch. |

For canvas assertions, sample a small region from the rendered WPF control at a fixed size and scale or inspect the
displayed value through the control's public interface. Choose coordinates and expected colors from the fixture.
Compare before and after, including a nearby control region. A changed document object or whole-image hash alone
cannot show that the intended part of a dependent view updated.

### Initial editor scenarios

| Editor or group | Edit and observable result |
|---|---|
| Tiles and Level | Paint a pixel in a tile used by an open map. The referenced map cell repaints with the new pixel while its tile ID and an unrelated cell stay the same. In a separate case, paint a map cell or move a level object, reopen, check the exported cell or coordinate and assert it at game startup. |
| Sprites, Palette, Animation, Charset | Change a sprite pixel used by an animation or game preview, change one editable color used there, adjust a frame, or alter one glyph. Check the corresponding consumer, stored value and target encoding. Use a fixed frame or a selected glyph so timing cannot mask the result. |
| Sound | Change one event or sound effect parameter in the visible editor. Check the affected pattern or preview state, reopen and verify the exact event, and assert the corresponding target audio data enters the build. When playback is available, assert that the preview or runtime schedules the changed event using a test sink. |
| Entities, Data, Rules, Tech, Unit, Config | Change a path point, stat, rule, prerequisite, unit field or binding. Check the corresponding preview, dependent panel or runtime value where the project uses one. A strategy case should cover a real relationship, such as a stat used by a unit or tech entry. |
| Terrain, Hex, Scene, Track, Mesh, Generator | Change a height, cell, scene property, segment, vertex or seed. Read the resulting preview and check the exact field in the generated data. Use a fixed seed for generated content and verify the resulting map through its normal handoff. |
| Designer, Flow, Code | Move a widget or change its caption, edit a reachable flow transition, or change a source value with a known result. Check the preview or graph where available, reopen, build and assert the changed form or behavior. |
| Split, Manual, Tests | Change a split row, a second-screen manual entry or a game test script. Check the relevant preview or runner input and verify the effect through the actual consumer. Test scripts exercise the test runner, including a controlled failure when an assertion is changed. |

Record expectations per project and feature. Some data is consumed by a preview, tool or test runner instead of the
compiler. A missing propagation consumer or native export may be inapplicable only with a reason in the scenario.
If the project promises a dependency or build conversion, a missing update or unused export is a failure.

## Implementation method

1. **Catalog the scenarios.** Use the wizard's project inventory and production layout resolution to seed coverage.
   Keep expected values and editor sets explicit. Include the asset path, edit, consumer and refresh trigger, expected
   persisted value, build input, runtime check and required tools. Add a catalog check for missing editor scenarios
   and record which workspace families each case covers.
2. **Extend the existing WPF test harness.** Add an opt-in mode to `SmokeTest.cs` that runs project scenarios and
   writes a structured report. Reuse the window opening, pane lookup and control interaction in `EditorSafetyNet`,
   and the existing Open/Save smoke hooks. Give controls stable automation IDs as needed. For canvas tools, send the
   equivalent pointer input through the production control handler. Run on a WPF STA thread, use a bounded dispatcher
   wait for expected UI state, and initialize the consumer before the edit so stale previews are detectable. Never
   edit the document behind the control or call the refresh method to make a propagation assertion pass.
3. **Use real workspaces and save paths.** Create the wizard project or copy the source workspace and any supported
   dependencies into dedicated scratch storage. Use isolated IDE settings and output folders. For a supplied workspace,
   check that writes cannot escape the copy before editing or building it. Exercise the normal save, close and reopen
   paths. Add a case that switches projects in the same window and verifies that the second project shows its own
   assets. Keep disposable clones free of prior build artifacts.
4. **Exercise production build and run code.** Use the IDE's real export and build entry points. For source platforms,
   the existing `BuildSourcePlatformAsync(startEmulator: false)` path goes through `SourceBuildPlan` and
   `BuildPlanExecutor`. Use the separate Macintosh and DOS paths where applicable. Add a narrow smoke hook for build
   completion and output only where needed. Check semantic values in the staged build input instead of comparing
   entire artifacts. Reuse `HostGameTestDriver` and `GameTestRunner` where supported, and adapt an existing guest
   harness for one selected runtime probe. Keep toolchain and guest prerequisites configurable.
5. **Add CI in tiers.** Start with a vertical slice for Tiles → map, Level → runtime, Sprites → preview, and Sound →
   exported event. Run UI and save/reopen checks on Windows in the smoke stage, promote representative native builds
   to an opt-in or scheduled stage, and run selected guest probes serially. Build the IDE once. Run independent compile
   cases in parallel with separate work and report folders. Keep WPF operations within each process on its dispatcher,
   and serialize emulator, recording and shared-resource work.

## Reporting and acceptance

Write machine-readable JSON and a Markdown summary, with an optional JUnit report for CI. Each row identifies the
workspace, platform, profile, editor and asset. Record the outcome for load, edit, propagation, save, reopen, export,
build and run, including the expected and observed value and a path to any log or cropped screenshot. Write results
as cases finish so interruption preserves completed evidence. Store reports and failed scratch work under `build/`
or the smoke runner's temporary data directory.

Use `passed`, `failed`, `blocked`, `not-run` and `not-applicable` for individual checks. A build tool missing or a
baseline build failure blocks edit-to-build verification and leaves completed IDE stages visible. An intended test
with no scenario or no runtime assertion is `not-run`. A CI tier fails for a failed or missing required assertion and
surfaces missing prerequisites for required checks. Count only direct evidence in workspace pass totals.

The first slice is ready when the reports show each edit surviving reopen and reaching its consumer or build input,
and the representative build and runtime probes succeed. Prove the checks detect a regression by running the slice
with a deliberately disabled tile refresh and a deliberately stale exported input in disposable test runs. Complete
the suite when every applicable editor on the representative workspaces has a scenario, each declared dependency has
an observable assertion, and every distinct edit-to-build path has a representative build with the edited data consumed.
