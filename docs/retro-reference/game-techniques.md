# Game programming techniques

Methods that work on many of our targets. Most need only integer arithmetic. "8-bit" below means the 6502 and Z80
machines, "16-bit" the 8086 family and the 68000.

Contents: [lines](#lines-and-circles-bresenham), [fixed point](#fixed-point-and-tables), [3D](#3d),
[polygons](#filling-and-shading-polygons), [textures](#texture-mapping), [ray casting](#ray-casting),
[landscapes](#voxel-and-height-field-landscapes), [tile maps](#scrolling-tile-maps),
[isometric and hex](#isometric-and-hex-maps), [sprites](#sprites-and-animation), [collisions](#collision-detection),
[paths](#path-finding-and-mazes), [game AI](#computer-opponents-in-action-and-strategy-games),
[board games](#board-game-search), [speed](#making-it-fast-on-8088-to-486), [structure](#game-structure-and-design).

## Lines and circles (Bresenham)

For a line with `dx >= dy`, both positive: start with `d = 2*dy - dx`. For each `x`, plot; if `d < 0` add `2*dy`,
otherwise add `2*(dy - dx)` and step `y`. Swap and mirror for the other seven octants. Circles work the same way on one
octant, mirrored eight times.

## Fixed point and tables

Store a fraction as an integer scaled by a power of two: 8.8 (value times 256) on 16-bit machines, 16.16 on the 386.

- Add and subtract as normal integers. Take the whole part with a shift.
- Multiply: the product has twice the fraction bits, so shift it down once. Keep a double width result until the shift.
  In 8.8 that is a 32-bit product; in 16.16 it is 64 bits, which 386 assembly gives in two registers.
- Divide: first shift the dividend up by the fraction bits, in a double width register, then divide.
- Measure angles in 256 steps of a circle, so an angle is one byte and wraps by itself. Cosine is the sine table read
  64 entries further on.
- Put sine, cosine, perspective scale and screen row addresses in tables, built on the PC and exported as headers. It
  is faster than computing and it behaves the same on every machine.

Long distances show the rounding errors first. If far walls or objects jitter, give the tables more fraction bits.

8-bit: there is no multiply instruction on the 6502 or Z80. Use tables, or shifts and adds, and keep values in one byte
or two.

## 3D

**Rotation.** To turn a point by angle `a` in one plane:

```text
new_x = x * cos(a) - y * sin(a)
new_y = x * sin(a) + y * cos(a)
```

For three axes do this three times, on the pairs (y, z), (x, z) and (x, y). Use the old values on both lines (keep a
temporary). The order of the axes changes the result, so fix one order. With many points, multiply the three rotations
into one 3 x 3 matrix once per frame; then each point costs nine multiplications. Always rotate the original model by
the total angles. Rotating last frame's result again collects rounding errors and the object slowly loses its shape.

- **Perspective:** `screen_x = centre_x + x * d / z`, `screen_y = centre_y - y * d / z`, with
  `d = half_width / tan(field_of_view / 2)`. Clip against a near plane first, so `z` is never 0.
- **Hidden faces:** take the dot product of a face's normal with the view direction and skip faces turned away. After
  projection you can also test whether the corners run clockwise or anticlockwise on the screen.
- **Drawing order:** painter's algorithm, far to near. Sort faces by the depth of their centre. It fails when faces
  cross, or overlap in a circle.
- **BSP tree:** for scenery that does not move. Pick a wall, put everything behind it in one branch and everything in
  front in the other, cutting walls that cross it; repeat until a group cannot hide itself. To draw, visit the side away
  from the viewer, then the wall, then the viewer's side. Keep a bounding box per branch and skip branches outside the
  view. Build the tree on the PC and choose splitting walls that cut the fewest others.

8-bit: use a few points, faces or wireframe only, and convex objects, where hiding back faces is enough.

## Filling and shading polygons

**Convex polygon.** Keep two arrays with one entry per screen row: leftmost and rightmost `x`. Walk every edge row by
row, stepping `x` by a fixed point slope, and update both entries. Then draw one horizontal span per row. Skip rows
above and below the screen and limit each span to the screen edges. Split a concave shape into convex ones.

**Clipping.** For flat polygons it is enough to limit the spans. In 3D, clip the polygon against the near plane before
the projection: go round the edges, keep the corners in front of the plane, and add a new corner wherever an edge
crosses it. The same loop can be repeated for each other side of the view.

**Shading.** Use unit length normals and a unit length light direction, calculated in advance. The dot product is then
the brightness, from 0 to 1, with no division. Turn it into an index into a ramp of 16 or 32 palette colours. Rotate
the normals together with the points. For smooth (Gouraud) shading, give each corner the average normal of its faces,
and interpolate the brightness down the edges and along each span.

1-bit and 4-colour screens: replace the colour ramp with a set of dither patterns, chosen by brightness.

## Texture mapping

Correct perspective needs a division for every pixel, which is too slow. The usual trick is to draw along lines where
the depth is constant, because there the texture coordinate moves in equal steps.

- A vertical wall has constant depth down each screen column. A flat floor has it along each row. Divide once per column
  or row, then only add.
- A sloped surface also has such a direction, a slanted line on the screen. Draw the polygon along parallels of it.
- Simple stretching (equal steps across the whole face) is cheap but bends the picture when the face is at an angle.
  Cutting the face into smaller pieces hides much of the error.
- Make textures 64 or 256 pixels wide, so wrapping is a mask and finding a row is a shift.

## Ray casting

For first person mazes on a grid map. For each screen column, follow a ray through the map until it meets a wall.

1. Walk the ray's crossings of the vertical grid lines, stepping one cell at a time, until a solid cell.
2. Do the same for the horizontal grid lines.
3. Take the nearer hit. Its position along the cell side selects the texture column.
4. The wall height is a constant divided by the distance. Draw that column, then ceiling above and floor below.

Use the distance measured straight ahead, not along the ray: multiply by the cosine of the angle between the ray and
the view direction. Without this, flat walls bulge (the fish-eye effect). Do the multiplication with enough fraction
bits, or the walls become jagged. A table of wall heights by distance removes the division. Shading one of the two
wall directions darker makes corners visible for free.

Draw monsters and objects after the walls, far to near. Remember the wall distance of every column and skip object
columns that lie behind it.

Variations: cast one ray for two columns; draw into a smaller window; give each map cell a floor and ceiling height and
let the ray continue past low walls, keeping track of which part of the column is already filled.

8-bit: use 32 to 40 columns of character cells or wide pixels, one flat colour or pattern per wall, and heights from a
table.

## Voxel and height field landscapes

The map is two grids: height and colour. It cannot have caves or overhangs.

- **Blocks:** treat each map point as a small cube seen from the front. Project one point, draw a square whose size
  shrinks with distance, and draw far points before near ones. Shade it with a vertical ramp chosen by height. This
  shading breaks if the camera can roll or pitch.
- **Columns:** for each screen column, step along a ray from near to far. At each step, project the map height to a
  screen row. If it is above the highest row drawn so far in this column, fill the new part with the map colour. Stop at
  the view limit. No pixel is drawn twice. Take longer steps far away.

Fractal or plasma pictures make good height maps. For sparse 3D data, an octree (each cube split into eight, empty
cubes not stored) saves memory; in 2D the same idea is a quadtree.

## Scrolling tile maps

Store the world as tile numbers and draw only what is visible.

- **Hardware scroll:** make the video page wider and taller than the window, by at least one tile on each side. Move
  the display start (and the fine pixel shift) each frame. Only when a tile edge is crossed, draw one new row or column.
- **Wrap around:** use the video memory as a ring, so the picture never has to be copied back.
- **Spread the work:** a diagonal scroll can need a new row and a new column at once. Draw one now and the other on the
  next frame. With two video pages, update the hidden page first and the other after the flip.
- **Erasing sprites:** keep one clean copy of the background and copy rectangles from it. This is cheaper than
  redrawing every tile a sprite touched.
- A fixed status bar needs a hardware split screen or raster interrupt. Plan this before you write the scroller.
- **Parallax:** move far layers more slowly than near ones.

8-bit: scroll with the video chip's registers where it has them (C64, NES, Master System, Game Boy), or move whole
character cells.

## Isometric and hex maps

**Isometric:** a square map drawn as diamonds, usually twice as wide as high. With tile width `w` and height `h`:
`screen_x = (col - row) * w / 2`, `screen_y = (col + row) * h / 2`. Draw from the back (small `col + row`) to the
front, with objects in the same pass, so near things cover far ones. To find the tile under the mouse, solve the two
formulas for `col` and `row`.

**Hex:** use an ordinary two dimensional array and shift every second row by half a tile; each cell then has six
neighbours. For range and line of sight, walk from one hex to the other, each step to the neighbour nearest the target
direction. A walk from A to B can differ from B to A, so always walk from the same end, or one player sees a unit that
cannot see back.

## Sprites and animation

Keep the sprites in a list with position, speed, type and the background each one covers. Each frame: restore the
backgrounds (in reverse order of drawing), move, save the new background, draw, then show the frame. An animation is a
list of frames and a delay for each. A list that loops is a walk cycle; a list that ends can remove its sprite
(an explosion). Draw sprites whose feet are higher on the screen first, so overlaps look right.

**Clipping.** Intersect the sprite rectangle with the screen: skip it if nothing is left, otherwise adjust the source
start, width and height before the drawing loop. Never test inside the pixel loop. Another way is a hidden margin
around the screen at least as large as the biggest sprite, so that no clipping is needed, at the cost of memory.

**Transparent pixels**, from simple to fast:

| Method | How | Cost |
|---|---|---|
| Test each pixel | skip the key colour | slow, easy to clip and scale |
| Mask | `screen = (screen AND mask) OR sprite` | usual for planar and 1-bit screens |
| Runs per row | stored as "skip n, copy m" | small and fast; clipping is more work |
| Compiled | a program of store instructions, one routine per frame | fastest; big, hard to clip, scale or recolour |

A compiled sprite is made by a build tool from the picture: the pixel values become constants inside the instructions,
and transparent pixels produce no code at all. Clip such sprites with a hidden margin, or cut large ones into pieces
and call only the visible ones. 1-bit and 2-bit screens: prepare copies already shifted for each bit position in a byte,
if memory allows.

## Collision detection

Test in steps, cheapest first.

1. **Boxes:** two rectangles overlap if the larger of the left edges is not past the smaller of the right edges, and the
   same for top and bottom.
2. **Smaller boxes:** make the hit box smaller than the picture. It is very cheap, and near misses feel fair to the
   player. Give bullets tiny boxes.
3. **Masks:** only when boxes overlap, AND the two 1-bit masks in the shared area. Only needed where the exact shape
   matters for the game.

Other ways:

- **Walls:** keep a bit map or tile map of solid places and look up the cells the object is about to enter.
- **Grid of cells:** put each object in the cell that holds its corner and compare only nearby objects. With cells at
  least as big as the largest object, look at the 3 x 3 cells around. With objects smaller than half a cell, another
  way is to test within cells only, four times, with the grid shifted by half a cell in x, in y, and in both.
- **Sort by y:** compare an object only with the following ones until their top is below its bottom.
- **Do not test what cannot matter:** check the player and the bullets against enemies, not enemies with each other.
- **By colour:** reserve palette ranges for solid things and read the pixels you are about to cover. Simple, but it
  ties the art to the logic and reading video memory can be slow.

A fast object can jump over a thin wall in one frame. Move it in steps smaller than the wall.

## Path finding and mazes

**Shortest path on a grid (breadth first):** put the start in a queue. Take the oldest cell, and add each free,
unvisited neighbour, noting where it came from. Stop at the goal and follow the notes back. Flooding from the goal once
gives every monster its next step. **A\*** takes first the cell with the smallest "steps so far plus estimated steps
left" and visits fewer cells; with an estimate that is never too high it still finds a shortest path. Limit the search
distance, or spread one search over several frames.

8-bit: flood only a window around the player, with one byte per cell.

A perfect maze (one path between any two cells) by random walk: start with every wall closed. From the current cell,
choose at random a neighbour not yet visited, open the wall and move there. If there is none, go back to a visited cell
that still has one. It ends when all cells are visited. Keep four wall bits per cell. Solve it with a depth-first search
and an explicit stack; recursion is dangerous with small stacks.

## Computer opponents in action and strategy games

- **A few rules** are often enough: return fire; shoot only with a fair chance; with no target, move to where the enemy
  was last seen. Players read intention into simple reactions.
- **Randomness** within limits looks like thought. It also makes a good easy level.
- **Situation table:** list situations, each with an action; the closest match wins. It runs early and grows as you
  find weak spots. Let the rules have priorities, so their order in the file does not decide.
- **Chain of command:** a commander gives goals to units; units report progress; a level changes its plan when the
  reports no longer fit its goal. Coordinating units is much harder than choosing one unit's move.
- **Stop dithering:** a unit that decides afresh each turn can swing between two choices for ever. Keep the current
  plan unless another is clearly better.
- **Learn from people:** watch two players, ask why they move as they do, and turn the answers into weights.
- **Simulate:** where outcomes are random, let the PC play each fight thousands of times and store the win rates as a
  table for the game.

## Board game search

**Minimax with alpha-beta:** try moves, answer each with the opponent's best reply, and score the end positions. Stop
looking at a move as soon as one reply shows it is worse than a move already found.

- Try the likely good moves first; the cuts then happen much sooner.
- Search to depth 1, then 2, and so on until the time is used. Keep the best move of the last complete depth.
- Do not score a position in the middle of an exchange; search on until it is quiet.
- Remember scored positions in a table by a hash of the board, if there is memory.
- **Threat search** (line games such as five in a row): a threat forces the answer, so follow only chains of threats
  and their forced replies. This finds deep wins with very few positions.
- **Known results:** Connect Four is a win for the first player who starts in the middle column, and five in a row on
  15 x 15 is a first player win in common rule variants (L. Victor Allis). A fair game needs an extra opening rule.

8-bit: two to four moves deep is realistic. Undo moves on one board and do not copy it.

## Making it fast on 8088 to 486

First measure, then improve only what runs many times per frame.

- Work out positions and addresses once per row or object, not once per pixel. Draw spans, not single pixels.
- Replace multiply and divide with tables or shifts: `y * 320 = (y << 8) + (y << 6)`.
- The 8086 and 8088 shift only by 1 or by `CL`; shifts by a constant need a 186 or later. Moving a whole byte (low to
  high half of a register) is a free shift by 8.
- Use string instructions for copies and fills. Copy words, or double words on a 386, from an even address: copy the
  odd first or last byte separately.
- The bus to video memory is often the limit, above all on 8-bit cards. Write each pixel once, never read it back if
  you can avoid it, and copy only changed rectangles from a buffer in normal memory.
- Keep words and double words aligned, also local variables on the stack.
- 8088: the processor waits for memory, so short instructions and values in registers win.
- 386 and 486: use 32-bit registers for fixed point. On the 486, simple instructions beat the old complex ones, and
  using an address register right after loading it costs a cycle.
- Cycle tables do not include waiting for instructions and video memory. Time the real loop.

## Game structure and design

One loop: read input, update all objects, resolve collisions, draw, show. Keep each kind of object in one record type
with a type field, and keep levels and rules in data files.

- Run the logic at a fixed rate from a timer and draw as often as the machine allows. A loop counted in instructions
  is unplayable on a faster machine; so is a joystick read that counts loops.
- A frame rate with a fixed upper limit feels better than a changing one.
- Offer more than one way to the final goal in adventures and role games, so one missed item does not end the game.
- Write conditions such as "when the player has no lamp" as explicit rules; players will find every case you left out.
- Judge features by what the player sees. A cheap trick that looks right is better than an exact method that is slow.

## Effects

- **Fire:** put random hot values on the bottom row; make each pixel the average of the pixels below it, a little
  cooler. A palette from black through red and yellow to white does the colour.
- **Stars:** a list of points with a depth; faster and brighter when near.
- **Palette tricks:** fades, flashes and moving water cost almost nothing, because no pixel changes.
