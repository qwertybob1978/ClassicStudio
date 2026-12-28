# In depth: levels and maps

[Back to chapter 21](../21-levels-maps.md) | [Course index](../README.md)

Welcome. A map is where your rules come to life, and how you store it decides what is easy to change. This page compares
ways of describing a world and shows how a program can check your levels for you. It is all extra reading.

## Ways to describe a world

Choose by what your game needs to ask often, such as "what is here?" or "where can I go?".

| Representation | Stores | Strength | Weakness |
|---|---|---|---|
| Tile map | a tile number per cell | simple; fast collision by lookup | memory grows with area |
| Metatiles | a map of blocks, blocks made of tiles | much smaller | less freedom |
| Object list | things with positions | sparse worlds | searching |
| Line segments | edges | slopes and angles | collision mathematics |
| Graph | places and links | adventures, routes | no geometry |

You are free to mix them, and many games do. Orbit Pinball keeps a tile map for what is **drawn** and a list of segments
for what the ball **bounces off**, which gives smooth walls but means that moving a wall needs two edits. Every
duplicated fact needs a check that the copies agree.

## Sizes

| Map | Cells | At one byte a cell |
|---|---|---|
| Cellar Chase, 27 x 17 | 459 | 459 bytes |
| Ember Ledges screen, 32 x 21 | 672 | 672 bytes |
| Metro Planner, 32 x 18 | 576 | 576 bytes |
| pinball table, 24 x 72 | 1728 | 1728 bytes |
| Mars Conquest, 64 x 64 | 4096 | 4 KB before compression |

If only four kinds of tile exist, two bits a cell suffice, at the cost of shifting and masking on every look.

## Scrolling

Scrolling looks simple and can be costly, so think about it before your levels grow.

A screen larger than the view costs time to move. Old machines offer help of different kinds: hardware fine scrolling on
the C64 and Amiga, a display start address on the PC, little on others. A software answer is to move the view in **whole
cells**, as Orbit Pinball does, and to redraw only cells that changed by keeping a **shadow** copy of what is on screen.
Design follows: a camera that moves in steps must be predictable, and a fast ball needs the view centred early.

## Validation

A check worth having answers "can this level be completed?" and tells you **where** it fails, which saves you from
playing every level after every edit.

```mermaid
flowchart TD
    L["Edited level"] --> F{"One start, valid symbols?"}
    F -->|no| R["Report the cell"]
    F -->|yes| P["Flood fill from the start"]
    P --> U{"All targets reached?"}
    U -->|no| R
    U -->|yes| S["Save and export"]
```

Your level is checked in two stages: first whether the data makes sense, then whether the player can reach every target.

A **flood fill** visits the start, then every free neighbour of each visited cell, until nothing new appears. It takes
time proportional to the number of cells. It proves connection, not playability: it ignores enemies, jump height and
one-way ledges unless you teach it those rules. A check for a platform game must simulate the jump.

## Generated maps

Levels can be made by program: rooms and corridors in dungeon games since *Rogue*, noise for landscapes, cellular rules
for caves. Seeds make results repeatable. A generator needs a validator more than a hand editor does, and a way to reject
and retry. The repository's Generator editor comes with reachability tests over many seeds.

A **perfect maze** (exactly one path between any two cells) can be carved by a random walk with backtracking. It is poor
for chase games, which need loops.

## Naming and order

Give levels names, as Depot Shift and the harbour charters do: names help testers report faults. Keep the order in the
data, so that reordering is an edit, not a change of code. Save and replay a solution per level when you can; after an
engine change you will know which levels broke.

## Your next step

Break one of your levels on purpose, for example by walling off a target, and see whether your check notices. If it does
not, you have found your next small task. Chapter 22 adds sound to the world.

## Further reading

- Noor Shaker, Julian Togelius and Mark J. Nelson, *Procedural Content Generation in Games* (2016).
- Jamis Buck, *Mazes for Programmers* (2015).
- [Game programming techniques](../../../retro-reference/game-techniques.md#scrolling-tile-maps) in this repository.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
