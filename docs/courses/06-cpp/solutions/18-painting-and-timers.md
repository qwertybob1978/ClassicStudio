# Solutions for chapter 18

[Back to the chapter](../18-painting-and-timers.md)

The canvas and the counting painter are in [`ch18.cpp`](ch18.cpp).

## 1. Marks

In `paint`, after the bar, add a loop of ten: `painter.line(x, 0, x, 3, pp::BLACK)` with
`x = i * painter.width() / 10`.

## 2. Every second

In `start()`: add the canvas, connect `tick` to a function that calls `bar_->advance()`, and call
`set_tick_interval(1000)`. In the test, each `step()` without a waiting event moves the fake clock to the next tick.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
