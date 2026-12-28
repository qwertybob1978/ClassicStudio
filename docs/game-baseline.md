# Existing game baseline

The project matrix enumerates the games currently offered by the New Project wizard. The initial inventory includes
40,240 platform, profile and template combinations for 28 platforms, with shared settings and language templates
included as offered. Inventory rows start with build and start marked `not tried`. The table below records the first
automated PAL C64 audit. It includes Crater Duel for comparison.

## Reproduce the audit

Run from the repository root in PowerShell with cc65 and VICE configured. The matrix writes `projects.json`,
`projects.md` and `projects.junit.xml` under the selected folder.

```powershell
$env:CMS_PROJECT_MATRIX = Join-Path (Get-Location) 'ci-out\game-baseline'
$env:CMS_PROJECT_MATRIX_GAMES = '1'
$env:CMS_PROJECT_MATRIX_ONLY = 'c64/c64-pal'
$env:CMS_PROJECT_MATRIX_RUN = '1'
dotnet test tests/ClassicMacIde.Core.Tests -c Release --filter FullyQualifiedName~ProjectMatrixTests
```

Set `CMS_PROJECT_MATRIX_INVENTORY=1` and clear `CMS_PROJECT_MATRIX_ONLY` to enumerate every wizard game and
edition. Use `CMS_PROJECT_MATRIX_TEMPLATES` to select comma-separated template IDs. Set `CMS_PROJECT_MATRIX_CAPTURES`
to a directory to save clean screenshots after verified VICE starts.

## PAL C64 audit on 28 December 2026

The three games that exceeded the boundary (Cellar Chase, Ember Ledges and Torchlight Crypt) have since been fixed.
`C64GameMemoryTests` now checks the boundary for every C64 game on the shared graphics layer. The table records the
audit as it ran, before those fixes.

Built with cc65 and sampled in VICE 3.10. A verified start reached the first linked frame submission within
12 million emulated cycles. Some games wait for input at the title or draw only after a turn, so frame submissions
during an idle startup sample do not determine their gameplay limits. Baseline gameplay timing, art, sound and
screenshot reviews are open. Three editions exceeded the VIC-II boundary and six others did not submit a frame in this
run. The automated test reports those editions as failures.

| Template | Build | Start | Fit | Startup frames/s | Finding |
|---|---|---|---|---|---|
| `bellroot-caravan` | yes | not tried | fits linker regions (42395 bytes free in MAIN) |  |  |
| `bellroot-caravan+gfx` | yes | yes, VICE 3.10 | 6463 bytes before the VIC-II or C stack reservation | 44.85 |  |
| `canyon-strike+gfx` | yes | yes, VICE 3.10 | 785 bytes before the VIC-II or C stack reservation | 4.13 |  |
| `cellar-chase+gfx` | no | not tried | no |  | BSS reaches $8DAE; it must end below $8800 |
| `comet-courier+gfx` | yes | yes, VICE 3.10 | 2294 bytes before the VIC-II or C stack reservation | 2.77 |  |
| `crater-duel+gfx` | yes | yes, VICE 3.10 | 2327 bytes before the VIC-II or C stack reservation | 49.56 |  |
| `crypt-delve` | yes | not tried | fits linker regions (37098 bytes free in MAIN) |  |  |
| `crypt-delve+gfx` | yes | yes, VICE 3.10 | 3815 bytes before the VIC-II or C stack reservation | 0 |  |
| `depot-shift` | yes | not tried | fits linker regions (43715 bytes free in MAIN) |  |  |
| `depot-shift+gfx` | yes | no | 2648 bytes before the VIC-II or C stack reservation |  | VICE did not reach the game's first frame |
| `ember-ledges+gfx` | no | not tried | no |  | BSS reaches $8CEE; it must end below $8800 |
| `flip-fields` | yes | not tried | fits linker regions (42107 bytes free in MAIN) |  |  |
| `flip-fields+gfx` | yes | no | 2390 bytes before the VIC-II or C stack reservation |  | VICE did not reach the game's first frame |
| `floodplain-signals` | yes | not tried | fits linker regions (41949 bytes free in MAIN) |  |  |
| `floodplain-signals+gfx` | yes | yes, VICE 3.10 | 5825 bytes before the VIC-II or C stack reservation | 43.66 |  |
| `glass-archive+gfx` | yes | yes, VICE 3.10 | 6505 bytes before the VIC-II or C stack reservation | 45.72 |  |
| `harbor-management` | yes | not tried | fits linker regions (42325 bytes free in MAIN) |  |  |
| `harbor-management+gfx` | yes | no | 1745 bytes before the VIC-II or C stack reservation |  | VICE did not reach the game's first frame |
| `hcm` | yes | not tried | fits linker regions (22136 bytes free in MAIN) |  |  |
| `hcm+gfx` | yes | yes, VICE 3.10 | 452 bytes before the VIC-II or C stack reservation | 49.55 |  |
| `kiln-circuit+gfx` | yes | yes, VICE 3.10 | 8067 bytes before the VIC-II or C stack reservation | 24.83 |  |
| `link-flip-fields` | yes | not tried | fits linker regions (35345 bytes free in MAIN) |  |  |
| `link-flip-fields+gfx` | yes | no | 2149 bytes before the VIC-II or C stack reservation |  | VICE did not reach the game's first frame |
| `link-kiln-circuit+gfx` | yes | yes, VICE 3.10 | 2479 bytes before the VIC-II or C stack reservation | 49.26 |  |
| `link-pong-duel` | yes | not tried | fits linker regions (34412 bytes free in MAIN) |  |  |
| `link-pong-duel+gfx` | yes | yes, VICE 3.10 | 1726 bytes before the VIC-II or C stack reservation | 49.38 |  |
| `lucky-reels` | yes | not tried | fits linker regions (41648 bytes free in MAIN) |  |  |
| `lucky-reels+gfx` | yes | yes, VICE 3.10 | 1447 bytes before the VIC-II or C stack reservation | 49.6 |  |
| `mars-conquest+gfx` | yes | yes, VICE 3.10 | 2667 bytes before the VIC-II or C stack reservation | 69.72 |  |
| `pong-duel` | yes | not tried | fits linker regions (41152 bytes free in MAIN) |  |  |
| `pong-duel+gfx` | yes | yes, VICE 3.10 | 8103 bytes before the VIC-II or C stack reservation | 0.45 |  |
| `portable-puzzle` | yes | not tried | fits linker regions (49026 bytes free in MAIN) |  |  |
| `sprite-game` | yes | not tried | fits linker regions (50420 bytes free in MAIN) |  |  |
| `starfall-guard+gfx` | yes | yes, VICE 3.10 | 328 bytes before the VIC-II or C stack reservation | 3.34 |  |
| `sunset-circuit+gfx` | yes | no | 1168 bytes before the VIC-II or C stack reservation |  | VICE did not reach the game's first frame |
| `torchlight-crypt+gfx` | no | not tried | no |  | BSS reaches $97BB; it must end below $8800 |
| `touchline-football` | yes | not tried | fits linker regions (42730 bytes free in MAIN) |  |  |
| `touchline-football+gfx` | yes | no | 1050 bytes before the VIC-II or C stack reservation |  | VICE did not reach the game's first frame |
| `twentyone-table` | yes | not tried | fits linker regions (42479 bytes free in MAIN) |  |  |
| `twentyone-table+gfx` | yes | yes, VICE 3.10 | 2078 bytes before the VIC-II or C stack reservation | 49.67 |  |
| `vector-arena+gfx` | yes | yes, VICE 3.10 | 8493 bytes before the VIC-II or C stack reservation | 0 |  |
| `watershed-strategy` | yes | not tried | fits linker regions (40163 bytes free in MAIN) |  |  |
| `watershed-strategy+gfx` | yes | yes, VICE 3.10 | 690 bytes before the VIC-II or C stack reservation | 2.89 |  |
