# 18. Painting and timers

## Goal

At the end you can draw in a window and change the picture as time passes.

## Words you need

- **Canvas**: an area of a window that your program draws itself.
- **Painter**: the object with the drawing functions: lines, rectangles, text.
- **Invalidate**: to say "this picture is out of date, draw it again".
- **Tick**: an event that comes again and again after a set time.

## The system decides when you draw

Derive from `pp::Canvas` and write `paint(pp::Painter &)`. You do **not** call `paint` yourself. The system calls it when
the area must be drawn: when the window opens, when another window moves away from it, and after you called
`invalidate()`. It may call it many times.

```mermaid
sequenceDiagram
    participant Canvas
    participant Window
    participant System
    Window->>Canvas: advance()
    Canvas->>System: invalidate()
    System->>Canvas: paint(painter)
    Canvas->>System: line, line, line
```

This gives one firm rule: **`paint` only reads and draws.** If `paint` changed the data, the program would behave
differently when the user moved windows about.

Keep what you show in members, and draw from them:

<!-- quote: docs/courses/06-cpp/solutions/ch18.cpp -->
```cpp
    virtual void paint(pp::Painter &painter)
    {
        const int length = painter.width() * seconds_ / 60;
        for (int x = 0; x < length; x += 2) {
            painter.line(x, 0, x, painter.height() - 1, painter.mono() ? pp::BLACK : pp::NAVY);
        }
    }
```

`painter.mono()` is `true` on a screen with only black and white, such as Hercules. There a dark blue line and a black
line look the same or vanish, so the program chooses.

## Time

Never wait in a loop for time to pass: the whole desktop would wait with you. Ask for ticks:
`set_tick_interval(500)` and connect `tick`. The clock example (`platforms/panelspp/examples/clock`) does this.

## Testing drawing

`CountingPainter` in the solution follows the interface `pp::Painter` and only counts. A test can then say how many
lines were drawn and in which colour, for a colour screen and a black and white one. Draw the simplest picture that
answers the user's question; it is also the easiest to test.

## Follow along

1. Run `python build.py 18`. You see `3 checks, 0 failed`.
2. Work out why half a minute gives 25 lines on a canvas 100 wide.

## Exercises

1. **Marks.** Draw ten small marks above the bar. *Check:* the line count rises by ten.
2. **Every second.** Make a window that calls `advance()` from `tick` every second. *Check:* with `FakeBackend`, post no
   events and call `step()` a few times; the fake moves its clock forward.

[`solutions/ch18.cpp`](solutions/ch18.cpp) and [notes](solutions/18-painting-and-timers.md)

## Common mistakes

- Changing data inside `paint`.
- Forgetting `invalidate()`: the old picture stays until something covers the window.

**In depth:** [background and reference for advanced readers](in-depth/18-painting-and-timers.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
