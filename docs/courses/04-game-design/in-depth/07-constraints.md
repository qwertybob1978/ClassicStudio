# In depth: constraints as a design tool

[Back to chapter 7](../07-constraints.md) | [Course index](../README.md)

Welcome. Limits can feel like the enemy, yet they make many decisions for you and often lead to the cleverest ideas.
This page is part reference table and part encouragement. You do not need it to finish the course.

## Reference: what the common machines offer

Keep this table at hand when you choose a machine: it tells you quickly what will be easy and what will need thought.
The figures are nominal ones for the usual modes. Video standards, models and tricks change them; check the hardware
manual before relying on one.

| Machine and mode | Resolution | Colours | Moving objects | Sound |
|---|---|---|---|---|
| Commodore 64, bitmap or text | 320 x 200 (160 x 200 multicolour) | 16, with per-cell limits | 8 hardware sprites of 24 x 21 per line | SID, 3 voices |
| ZX Spectrum 48K | 256 x 192 | 15 shades; two per 8 x 8 cell | none in hardware | 1-bit beeper |
| Apple IIe Hi-Res | 280 x 192 | few, tied to position | none in hardware | 1-bit speaker |
| NES | 256 x 240 | palettes from a fixed set | 64 sprites, 8 per line | 5 channels |
| PC CGA | 320 x 200 | 4 from fixed palettes | none in hardware | PC speaker |
| PC Hercules | 720 x 348 | 1 | none in hardware | PC speaker |
| PC VGA mode 13h | 320 x 200 | 256 from 262,144 | none in hardware | speaker or a sound card |
| Amiga (original chipset) | 320 x 256 (PAL) | up to 32, more in special modes | 8 hardware sprites, plus the blitter | Paula, 4 channels |
| Macintosh Plus | 512 x 342 | 1 | none in hardware | 1 sampled output, mono |

## Memory maps decide, not memory sizes

A "64K" machine does not offer 64K to a game. ROM, screen, stack and the video chip's window take their share. The
repository's Commodore 64 builds must keep program and tables below address `$8800`, where the graphics bank begins. That
single number is why some games are absent there, and why sound was dropped from others: the racing manual counts about
1.2 KB for the sound code with about 1.1 KB left.

A **budget** written at the start protects you from late surprises, such as finding out in the last week that the third
level does not fit:

| Item | Bytes per unit | Units | Total |
|---|---|---|---|
| level map, one byte a cell, 27 x 17 | 459 | 3 | 1377 |
| 8 x 8 tile, one bit a pixel | 8 | 64 | 512 |
| 16 x 16 sprite, one bit a pixel | 32 | 16 | 512 |

The first line is Cellar Chase's real map size; the others are illustrations.

## Time is a constraint too

A 1 MHz 6502 at 50 pictures a second has roughly 20,000 cycles for one frame, minus what the video chip steals. A 4.77
MHz 8088 has about 95,000 clock cycles per frame at 50 Hz, but each instruction costs many of them. These numbers matter
to you because they decide what your design can ask of the machine:

- the number of moving things is a design decision;
- turn-based games are nearly unaffected;
- a full-screen change every frame is usually impossible; design a mostly still background.

Cellar Chase spreads one search for the ghosts over several frames (24 cells a frame) instead of doing it at once. A
designer can ask for the same: an enemy that thinks every few frames looks no less clever.

## Constraints and famous solutions

You are in good company. Some well-loved tricks were born because there was no room to do things the plain way.

- On the NES and elsewhere, sprites shared between bushes and clouds, or mirrored halves, saved scarce tile memory.
- *Pitfall!* (1982) on the Atari 2600 is reported to generate its 255 screens from a small counter-like routine rather
  than store them.
- *Elite* (1984) generated its galaxies from seed values.

The common idea is to **generate or reuse rather than store**. It trades memory for design control: you can no longer
place each thing by hand, so you need a way to reject bad results. The repository's Generator editor and its
reachability tests are the modern form of that check.

## One-colour screens as a design problem

The repository's rule is that Hercules and black-and-white Macintosh editions get art drawn for their resolution, not
converted colour art. Why? Colour carries information which conversion destroys: two colours of equal brightness become
the same grey, and a dithered sprite dissolves into a dithered floor.

| Colour did this | One-colour replacement |
|---|---|
| told friend from foe | silhouette, or outline against solid |
| showed selection | inverse video, a blinking frame |
| separated ground from figure | patterns on the ground, solid figures with a clear rim |
| ranked terrain | density of texture, sparse to dense |

The larger screens also give room: Cellar Chase uses 22 x 14 pixel cells on Hercules and 16 x 14 on the Macintosh.

## Self-imposed constraints

Game jams fix a theme and a deadline. Writers use forms; designers can too: one button; one screen; no text; five
colours. Try one on your next small project. A good constraint is **measurable** (you can tell whether you broke it) and
**removes a kind of decision** that was costing you time. A poor one only makes work, such as a memory limit on a
machine that has no such limit and no player who cares.

## Your next step

Write a budget of five lines for your own game: memory, picture size, moving things, sound and your own hours. Rough
numbers are fine. You will thank yourself later, and chapter 8 builds directly on it when you decide what to leave out.

## Further reading

- Nick Montfort and Ian Bogost, *Racing the Beam: The Atari Video Computer System* (2009).
- [PC video reference](../../../retro-reference/pc-video.md) and [PC sound reference](../../../retro-reference/pc-sound.md)
  in this repository.
- Robert Nystrom, *Game Programming Patterns*.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
