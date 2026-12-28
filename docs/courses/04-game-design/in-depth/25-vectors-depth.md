# In depth: vectors, projection and depth

[Back to chapter 25](../25-vectors-depth.md) | [Course index](../README.md)

Welcome. Pictures that seem to have depth are made with a little school mathematics, and you do not need to remember it
all beforehand. Take it one formula at a time. This page is entirely optional.

## Rotation and projection

You need this to turn a ship, a camera or a whole world. To turn a point by angle a in a plane:

```text
new_x = x * cos(a) - y * sin(a)
new_y = x * sin(a) + y * cos(a)
```

For three axes apply this to three pairs of coordinates. The order matters, so fix one. Old programs measure angles in
256 steps per circle, so an angle fits a byte and wraps by itself, and read sines from a table.

**Perspective** is what makes far things small, and it is just a division by distance:

```text
screen_x = centre_x + x * focal / z
screen_y = centre_y - y * focal / z
```

A thing twice as far away looks half as large. Points behind or very near the viewer must be rejected or **clipped**
first, since z near zero gives enormous values. The mesh module rejects a single point outside its near and far limits,
and cuts lines at the near plane. Division being slow on an 8088 or 68000, it can use a table of reciprocals.

## Seeing faces

Without this step your player sees the back of an object through its front.

The **dot product** of two vectors is `ax*bx + ay*by + az*bz`. Its sign says whether two directions agree. A face whose
outward normal points away from the viewer is hidden (**back-face culling**). For a single convex object this is enough.
For several, draw far to near (**painter's algorithm**), which fails when shapes interpenetrate or overlap in a circle.

```mermaid
flowchart LR
    M["Model points"] --> R["Rotate and place"]
    R --> C["Clip at near plane"]
    C --> P["Project"]
    P --> D["Draw lines or faces"]
```

Each point of a model takes this journey before you see it, and a fault in your picture can usually be traced to one of
these steps.

## Pseudo-3D roads

Here is a happy shortcut: Sunset Circuit does not rotate a world at all. It draws the road line by line. A line k below
the horizon shows the road at a distance proportional to 1 / k, and the road's half width grows in proportion to k. A
**curve** is added twice on the way out (to a heading, then to a sideways offset) so that the far road bends more than
the near one; a hill is added to the height. The effect is a convincing bend with a few additions per line.

It is a designer's friend and limit at once: corners can be seen coming only as far as the draw distance; there is no
turning round; track pieces are one-dimensional (length, curve, hill), which makes them easy to edit. The technique is
associated with arcade racers of the 1980s such as *Pole Position* and *Out Run*.

## Other ways to depth

| Technique | World | Known from |
|---|---|---|
| wireframe | any mesh | *Battlezone* (1980), *Elite* (1984) |
| ray casting | walls on a grid, one ray per screen column | *Wolfenstein 3D* (1992) |
| binary space partitioning | static walls, pre-sorted | *Doom* (1993) |
| height field | landscape without overhangs | voxel-style terrain |
| isometric | no perspective at all | many strategy games |

## Design consequences

Depth changes what your player can know, so think about these before you commit.

- Depth hides information: far things are a few pixels. Use markers and instruments, as Lantern Reach does with its
  compass strip and height gauge.
- Low picture rates make aiming hard: the manual reports about 4.5 pictures a second for Lantern Reach on a Hercules PC
  at a low emulator setting (an emulator figure, not timed on hardware). Give weapons generous arcs.
- Motion in three dimensions needs orientation cues: stars, a horizon, a lantern to steer by.
- Wireframe without hidden-line removal can be read inside out. Hide back faces or keep shapes simple.

## Your next step

Draw a square in perspective on paper with the two formulas, moving it twice as far away the second time. Seeing it
shrink by half makes the idea stick. Chapter 26 is about what other people see when they play.

## Further reading

- Michael Abrash, *Graphics Programming Black Book*.
- Fabien Sanglard, *Game Engine Black Book: Wolfenstein 3D*.
- [Game programming techniques](../../../retro-reference/game-techniques.md#3d) in this repository.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
