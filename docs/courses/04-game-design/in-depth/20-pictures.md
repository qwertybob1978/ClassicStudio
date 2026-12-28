# In depth: sprites, tiles and palette

[Back to chapter 20](../20-pictures.md) | [Course index](../README.md)

Welcome. You do not need to be an artist to make clear and pleasing pictures; you need a few habits. This page explains
how old machines store pixels and why that shapes what you draw. Read it for curiosity or when a picture will not
behave.

## How pixels are stored

The way a machine stores a picture decides what you can draw easily, so it helps to know yours.

| Scheme | Idea | Machines | Effect on art |
|---|---|---|---|
| Chunky (packed) | each pixel's number is together | VGA mode 13h: one byte a pixel; CGA: 2 bits | free choice per pixel |
| Planar | one bitplane per bit of the colour number | Amiga, EGA | more colours cost whole planes |
| Character plus attributes | a shape per cell, colours per cell | C64, ZX Spectrum | few colours in each cell |
| Tile and palette | tiles index a small palette | NES, Game Boy, Master System | art planned around palettes |

### Attribute clash

The ZX Spectrum stores one ink and one paper colour for each 8 x 8 cell. A red figure that walks over a green field
drags a square of wrong colour with it. Designers answered in three ways: draw the playfield in one colour, keep figures
aligned to cells, or design scenery so that colours change only on cell borders. The C64's multicolour mode eases the
problem by halving horizontal resolution.

### Palettes

The same "colour number 4" looks different on each machine, and some machines' palettes are fixed. So work with
**roles** (floor, wall, hero, danger) rather than hues, and give each platform real colours afterwards; then a port does
not break your design. PC CGA's graphics mode offers a background and three fixed companions from one of a few sets,
which is why many CGA games are cyan and magenta.

## Readability techniques

Your player must see at once what is what, even while busy. These habits help.

| Technique | Why it works |
|---|---|
| silhouette first | the shape is recognized before the detail |
| dark outline or light rim | separates figure from any floor |
| value contrast (light against dark) | survives grey screens and colour blindness |
| quiet floor, busy figures | attention goes where the action is |
| one light direction | tiles look consistent |

**Try this:** fill your sprite with one colour. If it is still recognizable, the silhouette carries it.

## Dithering

Dithering mixes two colours in a pattern so that the eye sees an in-between tone. **Ordered** dithering (the Bayer matrix)
uses a fixed threshold pattern; **error diffusion** (Floyd and Steinberg, 1976) passes each pixel's rounding error to its
neighbours. The HCM editions use error diffusion on the Amiga for photographs and ordered dithering on the 1-bit
Macintosh. Ordered patterns are stable under movement; error diffusion gives better still pictures and "swims" when
animated. For small sprites neither helps: draw by hand. That is the reason for the repository's rule that 1-bit games
get native art.

## Animation

You need far fewer frames than you might fear.

| Frames | Use |
|---|---|
| 1 | things that only move |
| 2 | walk, flap, blink: enough for a sense of life |
| 3 or 4 | smoother walk cycles |

Twelve principles of animation from Disney (Ollie Johnston and Frank Thomas, *The Illusion of Life*, 1981) include
**anticipation** and **squash and stretch**; even a two-frame enemy can anticipate, by crouching for a moment before a
hop. Frame time matters as much as frame count: the ledge engine switches the walk frame every fourth game frame.

## Sprite budgets and tricks

Old machines draw only a few moving objects well. These tricks from the repository show how to stay within that.

- Cellar Chase draws the map once with tiles and patches one cell when a dot is eaten; only three sprites move.
- Starfall Guard draws invaders as background tiles, so the formation costs no sprite slots. Only six sprite slots are
  used, which keeps the Commodore 64 within its eight hardware sprites.
- Mirroring a frame for the other direction halves art and memory; watch for things that should not mirror, such as a
  sword hand or lettering.

## Sizes used here for one-colour screens

| Screen | Cell size |
|---|---|
| Hercules 720 x 348 | 22 x 14 |
| compact Macintosh 512 x 342 | 16 x 14 |

The odd shapes come from fitting a fixed playfield into a particular screen and pixel shape.

## Legal note

A short but important note before you borrow anything.

Art is protected by copyright even when the rules of a game are not. Tracing another game's sprite and recolouring it is
copying. Draw your own, or use work whose licence you have read.

## Your next step

Draw one character at 16 x 16 pixels on squared paper, first as a plain silhouette. Show it to someone and ask what it
is. If they know, you are well on your way. Chapter 21 puts your figures into a world.

## Further reading

- Ari Feldman, *Designing Arcade Computer Game Graphics* (2001).
- Ollie Johnston and Frank Thomas, *The Illusion of Life*.
- [PC video reference](../../../retro-reference/pc-video.md) in this repository.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
