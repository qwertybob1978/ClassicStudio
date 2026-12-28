# In depth: states, loop, input and collision

[Back to chapter 24](../24-program.md) | [Course index](../README.md)

Welcome. Now we look inside the program: the loop, the states, the input and the collisions. It assumes a little
programming, and it is fine to read it slowly or to come back after the C course. Nothing later depends on it.

## Kinds of game loop

The loop decides whether your game runs at the same speed everywhere and whether a test can replay it, so it is worth
choosing with care.

| Loop | How time advances | Good | Bad |
|---|---|---|---|
| Run free | one update per picture, as fast as possible | trivial | speed depends on the machine |
| Lock to the screen | wait for the vertical blank | smooth, simple | slow pictures slow the game |
| Variable step | move by elapsed time | same speed everywhere | not repeatable; fast objects skip walls |
| Fixed step | run as many fixed updates as time requires, then draw | repeatable, stable | more code |

The fixed step is described well in Glenn Fiedler's article "Fix Your Timestep!". The repository's real-time engines count
frames: one call of the engine is one step. This makes a game **deterministic**, and accepts that a slow machine plays the
same race more slowly. Where drawing is very slow, the reduced racing edition performs two game steps per picture, which
keeps the pace by spending smoothness instead.

## Engine and view

```mermaid
classDiagram
    class Engine {
        state
        reset()
        tick()
    }
    class View {
        drawAll()
        drawFrame()
    }
    class Main {
        pollKey()
        playSounds()
    }
    class Backend {
        sprites()
        present()
    }
    Main --> Engine : drives
    Main --> View : calls
    View --> Engine : reads
    View --> Backend : draws through
```

The graphical games split the work like this: the engine knows nothing of screens, the view only reads the engine, and
one backend per machine does the drawing.

Why go to this trouble? The split pays you back three times: ports need only a backend; tests can run the engine on a PC
without a screen; and recorded input replays exactly. In the maze game, `maze_main.c` even works out which sound to play
by comparing values before and after the tick, so the engine needs no knowledge of sound.

## States

Title, play, pause, win and loss are states. A variable and a `switch` are enough for your first small game, so start
there. When each state grows its own input and drawing, give each a set of functions (a table of pointers in C). A
**state stack** suits pause menus: push the pause, pop back to play.

## Input

Poll once per step, translate keys into **intentions** ("want to go left") and let the engine decide what they do. Stored
intentions make controls forgiving and make scripted tests possible: a script supplies the same intentions.

## Collision

Use the cheapest test that gives a believable result.

| Method | Test | Use |
|---|---|---|
| Cell lookup | is the cell at (x / 8, y / 8) solid? | walls in tile games |
| Box overlap | four comparisons | actors and pickups |
| Circle | squared distance below squared radius | round things, no square root needed |
| Segment | closest point on the segment | pinball walls |
| Pixel mask | AND of bit masks | exact shapes, rarely needed |

Two faults are classic. **Tunnelling:** an object faster than a wall is thick jumps over it. The ledge engine moves one
pixel at a time, and pinball cuts each frame into four substeps so that a step is never longer than the ball's radius.
**Order:** when two things happen in one step, the code's order decides. In `maze_tick` the keeper moves and eats before
the collision test, so a lantern taken in the same step as a meeting saves you. Such orders are rules of your game, so
decide them on purpose and test them.

## Fixed point

Without floating point hardware, positions are integers scaled by a power of two. Pinball uses 8.8 (1/256 pixel); the
ledge engine keeps vertical speed in eighths and carries the remainder. Multiplying two 8.8 values gives 16.16: keep the
wider result, then shift right by 8.

## Entities

You do not need clever containers to begin with.

Small games use arrays of fixed size: three ghosts, three bombs. It costs no allocation, cannot fragment memory and has a
known worst case, which is why it suits 64 KB machines.

## Your next step

Find the loop in one of the repository's games, or in your own program, and write its steps in order as a numbered list.
Knowing that order will help you explain many strange faults. Chapter 25 adds the illusion of depth.

## Further reading

- Robert Nystrom, *Game Programming Patterns*: "Game Loop", "Update Method", "State".
- Glenn Fiedler, "Fix Your Timestep!".
- [Course 1, chapter 12](../../01-c/12-game-loop.md).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
