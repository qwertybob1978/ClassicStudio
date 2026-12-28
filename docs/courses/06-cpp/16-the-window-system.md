# 16. The window system: program, window, controls

## Goal

At the end you have a window with a label and buttons that react. You test it on your PC and run it under MS-DOS.

## Words you need

- **Framework**: a library that runs your program and calls your code when something happens.
- **Control** or **widget**: a thing in a window that the user sees or uses: a label, a button, a slider.
- **Backend**: the part that does the real drawing and waiting on one kind of machine.
- **Test double**: a stand-in used only in tests, such as a fake.

## A library that calls you

[PanelsPP](../../../platforms/panelspp/README.md) is our own class library for windows on MS-DOS Panels. In a C program
you write the loop: wait for a key, do something, wait again. Here the library has the loop. You write a class derived
from `pp::Window`, and the library calls your functions when the user does something.

```cpp
pp::Button *more = add(new pp::Button(pp::Rect(8, 20, 48, 16), "Add"));
more->clicked.connect(*this, &TallyWindow::on_add);
```

The first line makes a button and gives it to the window. `pp::Rect` says where it is: left, top, width, height. The
second line says: when this button is clicked, call `on_add` of this window (chapter 13).

```mermaid
classDiagram
    class Window {
        +open(title, width, height) bool
        +add(widget)
        +step() bool
    }
    class TallyWindow {
        +start() bool
    }
    class Widget
    class Backend
    Window <|-- TallyWindow
    Window *-- Widget : owns
    Widget <|-- Label
    Widget <|-- Button
    Window --> Backend : uses
```

Read it as: your `TallyWindow` is a `Window`; a window owns its widgets; labels and buttons are widgets; the window
talks to the machine only through a `Backend`.

## Ownership and failure

**The window owns what `add` accepts**, so you never delete a widget. `add` returns a null pointer when there was no
memory, and `connect` returns `false`. There are no exceptions, so `start()` checks every result and returns `false`
when something is missing:

<!-- quote: docs/courses/06-cpp/solutions/ch16.cpp -->
```cpp
        return label_ != 0 && more != 0 && clear != 0 &&
               more->clicked.connect(*this, &TallyWindow::on_add) &&
               clear->clicked.connect(*this, &TallyWindow::on_clear);
```

`&&` stops at the first part that is false, so `connect` is never called through a null pointer.

## What happens at a click

```mermaid
sequenceDiagram
    participant Test
    participant Backend
    participant Window
    participant Button
    Test->>Backend: click Add
    Test->>Window: step()
    Window->>Backend: wait for an event
    Backend-->>Window: button number
    Window->>Button: activate
    Button->>Window: clicked, on_add()
    Window->>Backend: set the label text
```

On the real machine the user clicks instead of the test, and `run()` calls `step()` again and again.

## Testing without a screen

`platforms/panelspp/tests/fake_backend.hpp` is a backend that only remembers what was asked. `backend.click("Add")`
puts a click in its list, `window.step()` handles one event, and `backend.find("2")` looks for a widget with that text.
So a test can use your window as a user does.

Show the window to the person it is for as early as you can, even if most buttons do nothing yet. What they say then is
much cheaper to act on than later.

## Follow along

1. Run `python build.py 16`. You see `10 checks, 0 failed`.
2. Read `platforms/panelspp/examples/stopwatch/`. `stopwatch.hpp` holds the rules, `stopwatch_window.hpp` the window.
3. Make your own folder with a `main.cpp` that includes `dwm_backend.hpp` and your window's header, and ends with
   `PP_PROGRAM(TallyWindow)`. That line writes the program's start for you.
4. In the IDE, make a project with the template **Multitasking desktop with C++ applications**. Put your folder at
   `src/apps/tally`, add the line `tally|Tally|cpp|apps/tally` to `src/apps.cfg`, and press Build & Run. Your program
   is now in the Start menu.

## Exercises

1. **Less.** Add a button that counts down and stops at zero. *Check:* write the test first, then try it in DOSBox.
2. **History.** Show the last three counts that were cleared. The stopwatch's laps work in the same way.

[`solutions/ch16.cpp`](solutions/ch16.cpp) and [notes](solutions/16-the-window-system.md)

## Common mistakes

- A slot of an object that ends before the window: the window then calls into nothing.
- Forgetting that `step()` handles **one** event. Call it once for each click you post.

**In depth:** [background and reference for advanced readers](in-depth/16-the-window-system.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
