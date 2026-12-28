# 16. The window system: program, window, controls

## Goal

At the end you have a PanelsPP window with controls that react, tested on your PC and run under MS-DOS.

## Explanation

[PanelsPP](../../../platforms/panelspp/README.md) is our own class library over the windows of MS-DOS Panels. A
program derives a class from `pp::Window`, adds widgets and connects their signals. `main.cpp` is one line:
`PP_PROGRAM(YourWindow)`.

```cpp
pp::Button *more = add(new pp::Button(pp::Rect(8, 20, 48, 16), "Add"));
more->clicked.connect(*this, &TallyWindow::on_add);
```

The window owns what `add` accepts. `add` returns null when there was no memory, and `connect` returns false. The
system calls your methods; your program does not have a loop of its own.

Read `platforms/panelspp/examples/stopwatch/`: `stopwatch.hpp` is the model, `stopwatch_window.hpp` the window.

**Design lesson: the framework calls you.** You fill in the places the library offers.

**Coding standard rule.** A window creates its widgets in `start()`, which returns false on failure.

**Practice: acceptance by the user.** Show the window to somebody early, with nothing behind the buttons if need be.

**Testing: a fake backend.** `platforms/panelspp/tests/fake_backend.hpp` remembers widgets instead of drawing them.
`backend.click("Add")` posts the click; `window.step()` handles it; `backend.find("2")` looks for the text.

## Follow along

1. Run `python build.py 16`.
2. Make a folder with a `main.cpp` holding `#include "dwm_backend.hpp"`, your window header and
   `PP_PROGRAM(TallyWindow)`.
3. In a desktop project add the line `tally|Tally|cpp|tally` to `src/apps.cfg`, put the folder under `src/apps/`, and
   press Build & Run. (Template **Multitasking desktop with C++ applications** shows the layout.)

## Exercises

1. Add a "Less" button that stops at zero. *Check:* a test first, then in DOSBox.
2. Add the stopwatch's lap idea: show the last three counts you cleared.

## Solutions

[`solutions/ch16.cpp`](solutions/ch16.cpp).

## What can go wrong

- A slot of an object that ends before the window: the window calls into nothing.
- `step()` handles one event: call it once per posted click.
