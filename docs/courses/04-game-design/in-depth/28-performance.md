# In depth: performance on small machines

[Back to chapter 28](../28-performance.md) | [Course index](../README.md)

Welcome. Making an old machine keep up is a puzzle, and many people find it one of the most enjoyable parts. This page
shows how to set a budget, measure and only then improve. It is optional.

## Budgets first

| Picture rate | Time per picture |
|---|---|
| 50 per second | 20 ms |
| 30 per second | 33 ms |
| 10 per second | 100 ms |

Why start with a budget? It tells you when you may stop optimizing. Divide the time among input, rules, drawing and
sound, and measure which part overruns. A rate that stays at 25 feels better than one that swings between 15 and 60.

## Measure

Please measure before you change anything, because guesses about slow code are often wrong, even for experienced
programmers. The graphics backends can be built with `RETRO_FPS` to show a frame counter. Other simple tools: change the
border colour at the start and end of a part, so that the band's height shows its cost (machines with a border
register), or count timer ticks around it. Measure on the target, or on an emulator set to the real speed; a modern PC
hides every problem.

## Moving fewer bytes

Drawing is usually the largest cost, because video memory is large and on many machines slow to reach.

| Screen | Bytes |
|---|---|
| Hercules 720 x 348, 1 bit | 31,320 |
| VGA 320 x 200, 1 byte a pixel | 64,000 |
| Amiga 320 x 256, 5 planes | 51,200 |

(Calculated from the resolution and depth; the layout in memory adds details.)

- **Shadow of the screen:** remember what each cell shows; redraw only if it differs (Starfall Guard, pinball).
- **Dirty rectangles:** note which areas changed and copy only those. The repository's `retro_gfx_dirty.h` keeps one bit
  per 8 x 8 cell and joins neighbouring cells before copying.
- **Static background:** draw once, restore only under moving things.

```mermaid
flowchart TD
    U["Update the game"] --> M["Mark changed cells"]
    M --> J["Join neighbouring cells"]
    J --> C["Copy only those areas"]
```

With dirty rectangles you change the game, mark what moved, merge neighbouring cells and copy only those areas.

## Spreading work

A task need not finish in one frame. Cellar Chase spreads its search over frames; the Mars flow field does the same with a
budget of cells per call. Keep the last finished answer in use while building the next. A slightly old answer usually
looks like a reaction time.

## Cheaper arithmetic

Try these only where your measurements point.

- Look up sines, reciprocals and screen row addresses in tables.
- Multiply by constants with shifts and adds where the compiler does not.
- Avoid division in inner loops; the 8086 and 68000 take many tens of cycles or more for it, and the 6502 has no multiply
  or divide at all.
- Avoid `long` on 8-bit machines; the reduced racing renderer uses 16-bit arithmetic only for this reason.

Instruction timings differ between processors and even versions; look them up in the processor manual, and remember that
on the 8088 fetching the instructions is often the limit, so short code is fast code.

## Algorithm before detail

Testing every object against every other costs about n squared / 2 tests: 45 for 10 objects, 4950 for 100. A grid of cells
reduces this to near neighbours. For three ghosts, the simple loop is the right one.

## The designer's levers

Sometimes the best cure is a design change rather than cleverer code.

| Lever | Saves |
|---|---|
| fewer moving things | drawing and logic |
| larger, still background | copying |
| smaller play window | everything |
| turn-based play | the deadline itself |
| slower but steady action | drawing |

## Do not optimize what is fast enough

Donald Knuth's remark that premature optimization is the root of all evil comes with a second half that is often left out:
the small critical part should not be passed up. Find it by measuring.

## Your next step

Time one part of your program, such as the drawing, and write the figure down. After one change, time it again. Seeing a
number improve is a small reward worth having. Chapter 29 is about sharing what you made.

## Further reading

- Michael Abrash, *Graphics Programming Black Book*.
- Jon Bentley, *Programming Pearls*.
- [Game programming techniques](../../../retro-reference/game-techniques.md#making-it-fast-on-8088-to-486).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
