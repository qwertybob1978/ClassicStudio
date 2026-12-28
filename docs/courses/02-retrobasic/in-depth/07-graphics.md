# 7. Drawing and moving shapes: in depth

[Back to the chapter](../07-graphics.md)

Welcome. Have you wondered what really happens when you `PRINT` a star, or why a moving shape flickers? This page follows
a character to the video card and gives you a classic way to draw straight lines.

## What a text screen is

In a PC text mode the video card holds two bytes for every position: a character code and an *attribute* (colours, or
on a monochrome card brightness, underline and blinking). The card draws the letter shapes from its own table, between fifty and
seventy times a second. A colour screen of 80 by 25 is thus only 4,000 bytes, at segment `B800h`; a monochrome card,
including the Hercules, keeps it at `B000h`. That is why character graphics were fast enough for action games on a
4.77 MHz machine.

RetroBASIC does not write into that memory directly. Its DOS console asks the BIOS (interrupt `10h`): one call to move
the cursor and another to write a character, for every character. This works in any text mode and on any compatible
card, and it is much slower than writing to video memory. For animation, therefore, change as little as possible: erase
and redraw the moving shape, not the whole picture.

```mermaid
sequenceDiagram
    participant P as program
    participant R as runtime
    participant B as BIOS
    participant V as video card
    P->>R: PRINT "*"
    R->>B: set cursor
    R->>B: write character
    B->>V: two bytes in video memory
```

The diagram shows one printed character passing from the program through the runtime and the BIOS to the video card.

## The runtime's cursor

If text appears in an unexpected place, one of these rules is usually the reason.

- `LOCATE` positions beyond the screen are moved back to the last row or column; 0 keeps the current row or column.
- Codes below 32 and above 126 are written as a space, so the box-drawing characters of the PC code page are not
  available through `PRINT`. Draw frames with `+`, `-` and `|`.
- The wrap at the end of a line is *deferred*: after writing in column 80 the cursor waits there, and the next character
  starts the new line. A `PRINT ...;` that ends exactly in the bottom right corner therefore does not scroll by itself.
  Anything printed after it does, including the line end of a `PRINT` without `;`.
- When the program ends, the message of the DOS prompt follows the cursor, so place it below your picture first.

## Smooth animation

Erasing and redrawing in the obvious order leaves a moment in which the shape is absent; if the screen is refreshed
then, you see flicker. Three remedies, in increasing order of effort:

1. Erase and redraw with as little in between as possible. Do the calculations first.
2. Draw only when something has changed.
3. Prepare the picture elsewhere and copy it in one go, or switch between two video pages. These need access that
   RetroBASIC does not offer; see the C course.

## Speed set by a delay loop

`Pause` counts to 2000 and does nothing else. Open Watcom keeps the loop even with optimization on: the code loads,
increments and compares a variable in memory on every round. How long that takes depends entirely on the processor. On
a 4.77 MHz machine it is of the order of some tens of milliseconds (an estimate from published instruction timings, not
measured here); on a 386 it is scarcely visible. Early PC games that were paced this way became unplayable on faster
computers. A clock is the proper remedy, but `TIMER` counts only whole seconds, so RetroBASIC programs still need such
loops. Keep the count in one `CONST` so that it can be tuned.

## Lines on a grid

The classic way to draw a straight line with whole numbers only is Jack Bresenham's algorithm, published in 1965 for a
digital plotter. It keeps an *error term*, the distance between the ideal line and the point chosen, and steps along the
longer side, moving sideways when the error grows large. The form below works in every direction. It prints the points
rather than drawing them:

<!-- basic: d07a -->
```basic
x = 1 : y = 1
x1 = 7 : y1 = 4
dx = ABS(x1 - x) : sx = SGN(x1 - x)
dy = -ABS(y1 - y) : sy = SGN(y1 - y)
e = dx + dy

DO
  PRINT "("; LTRIM$(STR$(x)); ","; LTRIM$(STR$(y)); ") ";
  IF x = x1 AND y = y1 THEN EXIT DO
  e2 = 2 * e
  IF e2 >= dy THEN e = e + dy : x = x + sx
  IF e2 <= dx THEN e = e + dx : y = y + sy
LOOP
PRINT
```

<!-- output: d07a -->
```text
(1,1) (2,2) (3,2) (4,3) (5,3) (6,4) (7,4)
```

Replace the `PRINT` in the loop by `LOCATE y, x : PRINT "*";` and you have a line on the text screen.

## Pixels are not square

A 320 by 200 picture shown on a 4:3 screen has pixels that are taller than they are wide, by a factor of 1.2. A square
of 100 by 100 pixels looks like an upright rectangle. Text cells are further still from square, roughly twice as high
as wide, so a box needs about twice as many columns as rows to look square.

## Elsewhere

The bitmap statements (`SCREEN`, `LINE`, `CIRCLE`) are available only on the Commodore 64 (including the C64 Ultimate) and on the Commodore 128 in its 40 column profile.
There the VIC-II
chip limits the number of colours within each 8 by 8 cell. Put them under `#IF HAS("graphics")` in a portable program.
The lines left out are still checked for correct syntax, so a typing mistake there cannot hide until later.

## Further reading

- [PC video](../../../retro-reference/pc-video.md) in this repository.
- Michael Abrash, *Graphics Programming Black Book*.
- J. E. Bresenham, *Algorithm for computer control of a digital plotter* (IBM Systems Journal).

## Your next step

Change `x1` and `y1` in the line program and predict the points before you run it. After that, put the `LOCATE` version on
the screen and enjoy your own line drawing. [Chapter 8](../08-keyboard.md) then puts you in control with the keyboard.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
