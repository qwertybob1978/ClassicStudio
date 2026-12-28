# PanelsPP

A C++98 window library, the C++ counterpart of the Panels desktop. The plan is in
[the C++ track plan](../../docs/cpp-track-plan.md). Panels 1 (C) is unchanged.

## What is here

| Folder | Holds |
|---|---|
| `include/pp`, `src` | The classes: windows, labels, buttons, tool buttons, check boxes, sliders, progress bars, canvases, signals, fixed lists and text |
| `dos` | The backend for the DOS desktop, over `dwm.h` and LVGL, and `new`/`delete` on its heap |
| `examples` | Ten programs, listed below |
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

## Building for DOS

```powershell
platforms\panelspp\build-dos.ps1 -OutputDirectory C:\Temp\pp              # basics, tools and sheet, Hercules
platforms\panelspp\build-dos.ps1 -OutputDirectory C:\Temp\pp -Cpu 386     # all\build: all ten in one, protected mode
```

It needs Open Watcom (`WATCOM`) and the FreeRTOS kernel (`FREERTOS_KERNEL`), as the desktop does. The programs are in
the Start menu. Tune Deck plays the `.CTS` songs next to `DWM.EXE`.

A desktop project can have C++ programs too: a line `id|Title|cpp|folder` in `apps.cfg`, where the folder holds
`main.cpp` with `PP_PROGRAM` (C sources in it are linked too).

## State

- The PC tests pass (MinGW `g++ -std=c++98 -Wall -Wextra -Werror -pedantic`).
- All ten build with Open Watcom (`-wx -we`) and ran under DOSBox-X in real mode on a Hercules card. The protected mode
  build (`-Cpu 386`) was run on VGA with the spreadsheet, Tune Deck and File Manager. CGA builds were not run.
- There is one backend, for DOS. Not done: an Amiga backend and a redesigned shell in C++ (the examples run in the C
  shell of Panels). The IDE has no command for PanelsPP programs.

## PC tests

From this folder:

```sh
F="-std=c++98 -Wall -Wextra -Werror -pedantic -Iinclude -Itests"
g++ $F tests/test_core.cpp src/*.cpp -o core && ./core
gcc -std=c99 -c examples/spreadsheet/engine.c -o engine.o
g++ $F $(for d in examples/*/; do printf -- "-I$d "; done) tests/test_examples.cpp src/*.cpp engine.o -o examples && ./examples
```
