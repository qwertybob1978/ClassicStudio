# C++ editions of the games and apps

C++ copies of the programs that exist in C, for the platforms with a C++ compiler. The C originals are not changed.
This page is the inventory: what exists, where it runs and how far its C++ copy is. Keep it current.

## How a copy is made

- C++98, no exceptions, RTTI, standard library or `new`; no global object with a constructor
  ([coding standard](../../docs/cpp-coding-standard.md)). The models are plain classes in static memory with `reset()`,
  `start()` or `load()` instead of a constructor.
- Rules (model), keys (session), drawing (view) and the program (`main.cpp`) are separate. Sounds and
  `retro_gfx_present()` stay in `main.cpp`: `retro_sound.h` advances the tune from the file that includes it.
- The platform layer (`retro_gfx_<platform>.c`, `retro_game_<platform>.c`) stays in C and is linked in.
- Art, levels, rules and sounds come from the headers that ClassicStudio exports from the assets. Nothing is retyped;
  screen texts are copied from the C program.

| Folder | What it holds |
|---|---|
| `games/<name>/` | the C++ program |
| `games/expedition/`, `games/expedition-grid/` | the screen, main loop and maps that the four expedition games share |
| `games/flight/` | the screen helpers that Lantern Reach and Thistle Raid share |
| `link/<name>/` | the `main.cpp` of each two-machine edition (serial null-modem cable) |
| `common/` | what the copies share; `cms_link.hpp` is the C++ counterpart of `cslink_game.h` |
| `tests/` | unit tests of the rules and keys |
| `tools/` | the source exporter and the trace layers of the golden runs |
| `apps/<name>/` | the C++ program of an application template |
| `samples/` | copies of tutorial samples |

`python build.py apps ide --work <folder>` checks the applications and samples: the spreadsheet and word processor
against their C programs, the samples' classes and Retro68 builds, the desktop template and the edition templates.

## Build and test

ClassicStudio must have been built (the exporter references `src/ClassicMacIde.Cli/bin/Debug`). Build it again after a
change to the C game sources: an old build gives `golden` the old C code, and it then reports differences that are not there.

```
python platforms/cpp/build.py <program|all> <step...> --work <folder outside the repository>
```

| Step | What it does |
|---|---|
| `test` | unit tests with MinGW `g++ -std=c++98 -Wall -Wextra -Werror -pedantic` |
| `golden` | runs the C program and the C++ program on a PC backend with the same random key scripts and compares every frame and tone (graphics, built three ways: colour, Macintosh and Hercules art) or every screen call (text). The frame compared is the 256 x 192 logical screen: the native 1-bit pixels are not compared |
| `ide` | makes each program's C++ template as New Project does and builds it as Build and Run does, on every platform, then runs `editions` (for CI; needs all the toolchains) |
| `dos` | Open Watcom, 16-bit, `-wx -we` for the C++ files (W014 unused and, in the views, W716 are off: they come from the shared C headers) |
| `dosrun` | starts the DOS program in DOSBox-X (VGA and Hercules), types Q, checks that it ends |
| `amiga`, `atarist`, `arch`, `riscpc`, `mac` | cross builds with the flags of the IDE's own build plan |
| `editions` | makes and builds the windowed (GEM, Wimp), Amiga Workbench, 640-wide and two-machine editions of the C++ template |

## State

"Done" means: unit tests pass, the golden runs are identical to the C program, and it builds on every platform below.
The DOS editions were also started and quit in DOSBox-X, and the first screen of every game was looked at there (VGA,
Hercules and text; CGA for five of them). **None has been run on an emulator of the other platforms, and nobody has
played them.** Random key scripts do not reach every part of a game (later levels in particular).

### Games on the portable layer

Platforms: **P** = MS-DOS, Amiga, Macintosh, Atari ST (colour), Archimedes, Risc PC. The Atari ST monochrome monitor
offers only some games; those builds are not covered yet, for any program.

| Game | C sources | Platforms | Editions | C++ copy |
|---|---|---|---|---|
| Cellar Chase | `maze_*` | P | graphics | done |
| Depot Shift | `depot_*` | P | graphics, text | done |
| Flip Fields | `flip_*` | P | graphics, text | done |
| Twenty-One Table | `twentyone_*` | P | graphics, text | done |
| Lucky Reels | `reels_*` | P | graphics, text | done |
| Switchboard puzzle | `main.c` | P | text | done |
| Breakwater Ledger | `harbor_*`, `management_engine.h` | P | graphics, text | done |
| Watershed Councils | `watershed_*`, `strategy_engine.h` | P | graphics, text | done |
| Touchline Cup | `touchline_*`, `football_*` | P | graphics, text | done |
| Starfall Guard | `arcade_*` | P | graphics | done |
| Ember Ledges | `ledge_*` | P | graphics | done |
| Canyon Strike | `canyon_*` | P | graphics | done |
| Torchlight Crypt | `crypt_*` | P | graphics | done |
| Comet Courier | `comet_*` | P | graphics | done |
| Sunset Circuit | `race_*` | P | graphics | done |
| Vector Arena | `vector_arena_*`, `retro_mesh.*` | P | graphics | done |
| Orbit Pinball | `pinball_*` | P | graphics | done |
| Crypt Delve | `crypt_delve_*`, `retro_gen.*` | P | graphics, text | done |
| Pong Duel | `pong_duel_*`, `retro_input.*` | P | graphics, text | done |
| Bellroot Caravan | `bellroot_*`, `expedition_*` | P | graphics, text | done |
| Floodplain Signals | `floodplain_*`, `expedition_*` | P | graphics, text | done |
| Kiln Circuit | `kiln_circuit_*`, `expedition_*` | P | graphics | done |
| Glass Archive | `glass_archive_*`, `expedition_*` | P | graphics | done |
| HCM | `hcm_*` | P | graphics, text | done |
| Metro Planner | `metro_*` | P | graphics | done |
| Mars Conquest | `mars_*` | DOS, Amiga, Macintosh, Atari ST | graphics | done |
| Lantern Reach | `lantern_*`, `flight_*` | DOS (not CGA), Amiga, Macintosh, Atari ST mono | graphics | done |
| Thistle Raid | `thistle_*`, `flight_*` | as Lantern Reach | graphics | done |
| Ridgefall | `ridge_*`, `retro_terrain.*` | DOS VGA (386) | graphics | done |

### Other editions

| Edition | C++ copy |
|---|---|
| Atari GEM and RISC OS Wimp windows, Amiga Workbench windows | done: the same program with the window backend; built by the `editions` step |
| 640-wide (DOS VGA 640 x 480, Compaq plasma, Acorn mode 28) | done, as above |
| Two machines: Pong Duel, Flip Fields, Kiln Circuit, Mars Conquest | done (`link/`). On two DOSBox-X machines a C and a C++ edition play each other and report the same game |
| DOS Panels windows (`retro_game_dwm.c`, `retro_gfx_dos.c`) | the desktop build takes a C++ game project's `src/` as a `text` or `gfx` entry, one C++ game in a desktop. Flip Fields (text) and Cellar Chase (graphics) were started on Hercules; no key was pressed |

The two-machine editions were run only on DOS; on the Amiga, Atari ST and Macintosh they are built, not run.

### Apps and desktop programs

The DOS desktop programs have their C++ copies in `platforms/panelspp/examples`, on PanelsPP (see its README). There
the models have PC tests; they build with Open Watcom and ran under DOSBox-X.

| Program | C sources | Platforms with a C++ compiler | C++ copy |
|---|---|---|---|
| Stopwatch, converter, task list | `platforms/lvgl/examples` | DOS, Amiga, Atari ST, Acorn | done for DOS and Amiga Panels (`panelspp/examples`); not Atari ST or Acorn |
| Calculator | `lvgl/examples/calculator.c`, `desktop/apps/app_calc.c` | same | done for DOS and Amiga Panels; it follows the LVGL example, not the desktop's button layout |
| Mixer | `lvgl/examples/mixer.c` | same | done for DOS and Amiga Panels; a desktop window, not an LVGL form |
| Clock, Task Manager, File Manager, Tune Deck | `desktop/apps/app_*.c` | DOS | done |
| Spreadsheet window | `desktop/apps/grid_sheet.c` | DOS | done: the window in C++, on the C engine `sheet.c` |
| Control panel, Tracker, RetroLink | `desktop/apps/app_*.c` | DOS (Amiga Panels has a Tracker) | done for DOS; RetroLink was not connected to a host |
| Spreadsheet, character-cell program | `Apps/ss_text.c` | Atari ST, Archimedes | done (`apps/spreadsheet`): 24 runs of 20000 random keys give the same screens as the C program on a screen in memory; builds as the IDE does on both; not run on an emulator. The engine `sheet.c` and the terminal stay C |
| Spreadsheet, graphical programs | `Apps/ss_dos.c`, `ss_amiga.c`, `ss_mac.c` | DOS, Amiga, Macintosh | not started |
| Word processor, character-cell program | `Apps/wp_cpm_main.c` | Atari ST | done (`apps/wordprocessor`): 40 random key scripts give byte for byte the output of the C program; builds as the IDE does; not run on an emulator. `wp_core.c` stays C |
| Word processor, other platforms | `Apps/wp_amiga.c`, `wp_dos_*.c`, `wp_mac.c` | DOS, Amiga, Macintosh | not started |
| Macintosh and RISC OS desktop apps (Tune Deck, RetroLink, Wimp programs) | `platforms/mac/apps/`, `RiscOs/Wimp/` | Macintosh, Acorn | not started |
| Tutorial samples | `tutorial/samples/` | Macintosh, Amiga | `samples/`: hello-mac, notepad, text-adventure, serial-terminal (classes with PC tests in `tests/test_samples.cpp`; Retro68 builds; not run). `designer_form.*` there is what the form designer writes for the C project. Amiga MOD tracker: not started |

## IDE support

Done: C++ colours and code completion (members, `::`, the class around the caret, signature help, hover, PanelsPP; see
the [user manual](../../docs/userManual.md#c-files)); New Project templates named "..., C++" for every game above; Build
and Run of `.cpp` files on the six platforms. A new game also needs an entry in `CppEditions.Games`
(`src/ClassicMacIde.Core/Platforms/Source/CppEditions.cs`).

## Next

1. The apps marked "not started" above.
2. Running the C++ builds on the Amiga, Atari ST, Macintosh and Acorn emulators, and playing the games.

The course that teaches C++ on this code is in [docs/courses/06-cpp](../../docs/courses/06-cpp/README.md).

To add a game: export its sources (`tools/generate`), write the classes under `games/<name>/`, add an entry to
`PROGRAMS` in `build.py` and `tests/test_<name>.cpp`, then run all steps.
