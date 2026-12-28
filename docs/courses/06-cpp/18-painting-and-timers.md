# 18. Painting and timers

## Goal

At the end you can draw in a window and change the picture as time passes.

## Explanation

Derive from `pp::Canvas` and write `paint(pp::Painter &)`. The system calls it when the area must be drawn: at any
time, more than once. So `paint` only reads and draws. When your data changes, call `invalidate()`.

For time, `set_tick_interval(milliseconds)` and connect `tick`. Do not wait in a loop: the whole desktop waits with
you. The clock example (`platforms/panelspp/examples/clock`) is the pattern.

**Design lesson: state is not the picture.** Keep what you show in members; paint from them.

**Coding standard rule.** `paint` changes nothing.

**Practice: the simplest picture that answers the question.**

**Testing: a fake painter.** `CountingPainter` implements `pp::Painter` and counts lines, so a test can say how much
was drawn and in which colour, on a colour and on a one-bit screen (`painter.mono()`).

## Follow along

Run `python build.py 18`. On Hercules colours are black and white: see what `mono()` chooses.

## Exercises

1. Draw ten tick marks above the bar. *Check:* the line count rises by ten.
2. Make a window that calls `advance()` from `tick` every second. *Check:* with `FakeBackend`, post nothing and move
   `backend.time`.

## Solutions

[`solutions/ch18.cpp`](solutions/ch18.cpp).

## What can go wrong

- Changing data in `paint`: it then depends on how often windows are moved.
- Forgetting `invalidate()`: the picture stays old until something covers it.
