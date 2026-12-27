# PanelsPP

An early C++98 window library, the C++ counterpart of the Panels desktop. The plan is in
[the C++ track plan](../../docs/cpp-track-plan.md). Panels 1 (C) is unchanged.

## What is here

| Folder | Holds |
|---|---|
| `include/pp`, `src` | The classes: windows, labels, buttons, check boxes, sliders, progress bars, signals, fixed lists and text |
| `dos` | The backend for the DOS desktop, over `dwm.h` and LVGL, and `new`/`delete` on its heap |
| `examples` | Stopwatch, calculator, temperature converter and task list |
| `tests` | PC tests of the classes and examples, on a fake backend |

The code uses no exceptions, no run-time type information and no standard library. `new` returns null when memory is
short, and every caller checks it. A program derives a window from `pp::Window`, gives it `bool start()` and names it
in `PP_PROGRAM`.

## State

- The PC tests pass (MinGW `g++ -std=c++98`).
- There is one backend, for DOS. No script or IDE command builds the examples for a machine yet, and none has been run
  under DOS.
- Not done: the other six examples, an Amiga backend and the redesigned shell.

## PC tests

From this folder:

```sh
F="-std=c++98 -Wall -Wextra -Werror -pedantic -Iinclude -Itests"
g++ $F tests/test_core.cpp src/*.cpp -o core && ./core
g++ $F -Iexamples/calculator -Iexamples/stopwatch -Iexamples/tasks -Iexamples/temperature \
    tests/test_examples.cpp src/*.cpp -o examples && ./examples
```
