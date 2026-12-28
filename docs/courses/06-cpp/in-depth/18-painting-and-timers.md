# 18. Painting and timers: in depth

[Back to the chapter](../18-painting-and-timers.md)

Welcome! Drawing and timing are where a program comes alive, and where a slow machine lets you feel every wasted call.
Let us look at both.

## Retained and immediate drawing

A **retained** system keeps objects (labels, buttons) and redraws them itself; an **immediate** one asks you to draw the
pixels whenever needed. PanelsPP offers both: widgets are retained, a `Canvas` is immediate.

## The painter's algorithm and dirty rectangles

Drawing from back to front, so that nearer things cover farther ones, is the painter's algorithm. Redrawing everything is
simple but slow; a window system therefore records the **damaged** regions and clips drawing to them. A `paint` function
must not assume that everything it draws will be visible, or that it is called once.

## Timers

The PC's default timer tick is about 18.2 Hz, roughly 55 ms; a request for an exact interval of a few milliseconds cannot
be met with that clock alone. FreeRTOS supplies its own tick at a rate fixed by configuration.

PanelsPP's tick is **relative**: it fires when at least the interval has passed since the last one. Delays therefore
accumulate, and a counter of ticks drifts from real time. For a clock or an animation that must keep time, compute from
`now()`:

```cpp
const unsigned long seconds = (backend().now() - started_) / 1000u;
```

## Cost of drawing

On a slow machine the number of drawing calls matters. In the course's example a bar is drawn as lines two pixels apart,
which halves the calls; a filled rectangle would be cheaper still.

## Your next step

Make a clock that uses `now()` and another that counts ticks, and leave both running for a while. Watching them drift
apart is the best explanation there is.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
