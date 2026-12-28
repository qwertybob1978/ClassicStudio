# PanelsPP

A C++98 window library, the C++ counterpart of the Panels desktop. The plan is in
[the C++ track plan](../../docs/cpp-track-plan.md). Panels 1 (C) is unchanged.

## What is here

| Folder | Holds |
|---|---|
| `include/pp`, `src` | The classes: windows, labels, buttons, tool buttons, check boxes, sliders, progress bars, canvases, signals, fixed lists and text |
| `dos` | The backend for the desktop (DOS and Amiga), over `dwm.h` and LVGL, and `new`/`delete` on its heap |
| `shell` | The desktop shell itself as C++ classes, in place of the C shell `dwm_shell.c` |
| `examples` | Thirteen programs, listed below |
| `tests` | PC tests of the classes and examples, on a fake backend and fake systems |

The code uses no exceptions, no run-time type information and no standard library. `new` returns null when memory is
short, and every caller checks it. A program derives a window from `pp::Window`, gives it `bool start()` and names it
in `PP_PROGRAM`. Each example keeps its model apart from its window, and reaches the system through a small interface
that the tests replace.

## Examples

| Folder | Program | The C program it follows |
|---|---|---|
| `stopwatch`, `temperature`, `calculator`, `tasks` | Stopwatch, temperature converter, calculator, task list | `platforms/lvgl/examples` |
| `mixer` | Colour mixer | `platforms/lvgl/examples/mixer.c` |
| `clock` | Clock | `platforms/dos/desktop/apps/app_clock.c` |
| `taskman` | Task Manager | `app_taskman.c` |
| `files` | File Manager | `app_files.c` |
| `deck` | Tune Deck, on the desktop's music engine | `app_deck.c` |
| `spreadsheet` | Spreadsheet, on the portable C engine `sheet.c` | `grid_sheet.c` |
| `control` | Control Panel (DOS) | `app_control.c` |
| `tracker` | Tracker, on the desktop's music engine (DOS) | `app_tracker.c` |
| `retrolink` | RetroLink, on the agent core of `platforms/retrolink` (DOS) | `app_retrolink.c` |

## Building for DOS

```powershell
platforms\panelspp\build-dos.ps1 -OutputDirectory C:\Temp\pp              # basics, tools and sheet, Hercules
platforms\panelspp\build-dos.ps1 -OutputDirectory C:\Temp\pp -Cpu 386     # all\build: all ten in one, protected mode
```

It needs Open Watcom (`WATCOM`) and the FreeRTOS kernel (`FREERTOS_KERNEL`), as the desktop does. The programs are in
the Start menu. Tune Deck plays the `.CTS` songs next to `DWM.EXE`.

A desktop project can have C++ programs too: a line `id|Title|cpp|folder` in `apps.cfg`, where the folder holds
`main.cpp` with `PP_PROGRAM` (C sources in it are linked too).

In ClassicStudio: **New Project**, MS-DOS Panels, **Multitasking desktop with C++ applications** makes a project
with these programs in `src/apps/`.

## The C++ shell

`shell/` implements the interface of `dwm.h` as classes: `Theme`, `WindowManager`, `Programs`, `StartMenu`, `TaskBar`,
`Message`, `Input` and `Desktop`, with the rules that need no screen (stacking order, window placement, drag and size
limits, menu selection, clock) in `model.hpp`. It looks and behaves as the C shell does, and the C and C++ programs run
on it unchanged. It is a build option, not the default:

```powershell
platforms\dos\desktop\build-desktop.ps1 -ProjectDirectory <project> -CppShell     # DOS
```

```sh
CPPSHELL=1 PANELSPP=1 bash build.sh <output-folder>     # Amiga, in platforms/amiga/panels
```

`PANELSPP=1` puts nine of the examples (all but the File Manager, which needs a DOS file system) in the Start menu of
Amiga Panels, beside the C programs.

## State

- The PC tests pass (MinGW `g++ -std=c++98 -Wall -Wextra -Werror -pedantic`).
- The first ten build with Open Watcom (`-wx -we`) and ran under DOSBox-X in real mode on a Hercules card. The protected mode
  build (`-Cpu 386`) was run on VGA with the spreadsheet, Tune Deck and File Manager. CGA builds were not run.
- On the Amiga the nine examples of `PANELSPP=1` were started under WinUAE (A1200) in the C shell; their use beyond
  opening was not checked there. The tools' icon buttons and buttons are drawn without outlines on the Amiga's colour
  screen, as those of the C programs are.
- The C++ shell was compared with the C shell under DOSBox-X on a Hercules card: dragging, sizing, the Start menu, the
  Control Panel and closing gave the same pictures. On the Amiga it was built and started with two programs.
- The Control Panel example was run on Hercules (its first two settings changed there); the others were not tried.
  The Tracker played a song there, listed the songs, loaded another and scrolled its channels. RetroLink was started and stopped on DOSBox-X's emulated port; no
  host was connected to it.
- The IDE has no command for PanelsPP programs or for the C++ shell.

## PC tests

From this folder:

```sh
F="-std=c++98 -Wall -Wextra -Werror -pedantic -Iinclude -Itests"
g++ $F tests/test_core.cpp src/*.cpp -o core && ./core
g++ $F tests/test_shell.cpp -o shell && ./shell
gcc -std=c99 -c examples/spreadsheet/engine.c -o engine.o
gcc -std=c99 -I../retrolink/include -c examples/retrolink/core.c -o core.o
g++ $F -I../retrolink/include $(for d in examples/*/; do printf -- "-I$d "; done) tests/test_examples.cpp src/*.cpp engine.o core.o -o examples && ./examples
```
