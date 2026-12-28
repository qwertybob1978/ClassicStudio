# 13. Drawing: text mode, Hercules and VGA: in depth

[Back to the chapter](../13-drawing.md)

Welcome! Under every picture there is memory, laid out in the way the card likes to read it. Once you know the layout,
you can draw fast and understand odd stripes when you get it wrong.

## Text mode

A colour text screen of 80 by 25 is 4,000 bytes at `B800h`: for each cell a character code and an **attribute** (the
low four bits the foreground, the next three the background, the top bit blinking by default).

## Graphics memory is not always linear

You need this to work out where a pixel lives. Only one of these modes lets you simply count along:

| Mode | Layout |
|---|---|
| CGA 320 x 200, 4 colours | 4 pixels a byte; even lines at offset 0, odd lines at `2000h` |
| Hercules 720 x 348 | 8 pixels a byte, 90 bytes a line; four banks of lines |
| VGA mode 13h, 320 x 200, 256 colours | one byte a pixel, 64,000 bytes, linear |
| EGA and VGA planar modes | four bit planes behind the same address |

For a two-bank CGA line `y`, the offset of pixel `x` is `(y / 2) * 80 + x / 4`, plus `2000h` when `y` is odd. For
Hercules it is `(y & 3) * 2000h + (y / 4) * 90 + x / 8`. The interleaving reflects how these cards scanned their memory;
the [PC video notes](../../../retro-reference/pc-video.md) give the details, including the "snow" of the original CGA when
memory is written during display.

"Mode X" is an unofficial arrangement of VGA memory into planes with square pixels and several pages, made well known by
Michael Abrash's articles.

## Flicker and how to avoid it

Why does a picture flicker? Because the screen shows memory while you are still changing it. You can avoid that in
three ways.

Drawing directly on screen shows half-finished pictures. The remedies:

- **double buffering**: draw into ordinary memory, then copy;
- **dirty rectangles**: copy only what changed;
- **page flipping**: where the card has room for two pages, switch which one is shown during the retrace.

## Drawing lines

Bresenham's algorithm, devised at IBM in the 1960s to drive a plotter, draws a line with integer additions only. It keeps
an error term and steps in the other direction when the error passes a threshold:

```c
    int dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;

    for (;;) {
        plot(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
```

## Your next step

Plot a single pixel in each corner of the screen using the formula for your card. When all four appear where you expect
them, the rest is only loops.

## Further reading

- Michael Abrash, *Graphics Programming Black Book*.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
