# In depth: the core loop

[Back to chapter 3](../03-core-loop.md) | [Course index](../README.md)

Welcome. The core loop is the part of your game that your player will repeat more than anything else, so a little extra
care here pays back many times. This page takes one real loop apart, down to the pixels. Read as much as you like;
nothing later depends on it.

## Loops within loops

*Core loop* is trade vocabulary rather than a theory with one author. Draw yours at several time scales, because a game
can be excellent at one and empty at another, and you will not notice if you only look at one.

| Scale | Typical length | Cellar Chase | Metro Planner |
|---|---|---|---|
| Moment | under a second to a few seconds | steer, take the next turn | move the cursor, place a tile |
| Round | tens of seconds to minutes | clear a region, use a lantern | a few months: build, read demand, adjust tax |
| Session | minutes to an hour | clear the three cellars | grow one city to its goal |
| Long term | days | a better score | the harder cities |

A player forgives a weak long-term loop far more readily than a weak moment loop, since the moment loop is what they are
doing nearly all the time. So here is an order of work that will save you effort: make ten seconds of play right before
you write a second level.

## The loop as a learning machine

Raph Koster's *A Theory of Fun for Game Design* argues that much of the fun of a game comes from mastering patterns, and
that boredom sets in when nothing remains to learn. Daniel Cook's essay "The Chemistry of Game Design" (2007) models the
same idea as a chain of *skill atoms*: an action, a simulation that responds, feedback, and an updated model in the
player's head.

```mermaid
flowchart LR
    A["Player forms an idea"] --> B["Player acts"]
    B --> C["Rules respond"]
    C --> D["Game shows the result"]
    D --> E["Player corrects the idea"]
    E --> A
```

Go round the circle once: your player guesses, acts, sees how the rules answer and corrects the guess. A loop stops
being interesting when that last arrow carries nothing new. The cures follow from the circle: change the situation (new
level), change the rules (new element) or raise the precision asked (more speed, less margin).

## Reading a real loop: the frame of Cellar Chase

The engine [maze_engine.h](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/maze_engine.h) shows the machine's
loop, which runs many times within one loop of the player. One call of `maze_tick()` does this:

1. count the frame, and do nothing more while the "ready" pause runs;
2. move the keeper two pixels, one at a time;
3. spread the ghosts' map of distances a little further;
4. move each ghost at most one pixel;
5. test for collisions;
6. count down the fright time;
7. load the next cellar, or declare the win, when no dot is left.

```mermaid
sequenceDiagram
    participant P as Player
    participant M as Main loop
    participant E as Engine
    participant V as View
    P->>M: key press
    M->>E: set the wanted direction
    M->>E: maze_tick
    E->>E: keeper, ghosts, collisions
    V->>E: read the state
    V->>P: picture and sound
```

Notice that the key press only records a wish; the engine then advances the world and the view reads the result. That
stored wish matters for your player. A turn asked for slightly early is taken at the next opening, so the decision can
be made before the keeper arrives. Without it, the player would have to hit a window of one frame, and the loop would be
about reflexes instead of routes.

## Speed ratios are design

The keeper moves two pixels a frame and a ghost one. A frightened ghost moves only every second frame. Fright lasts 300
frames in the first cellar, 210 in the second and 120 in the third. With 8-pixel cells, the keeper can therefore cover
about 75 cells during the first cellar's fright and about 30 during the third's, while a frightened ghost wanders at a
quarter of the keeper's speed. These four numbers set the rhythm of the middle loop, and you can change the feel of the
game by changing any of them: when to take a lantern and how far to chase.

## Turn-based and real-time loops

| | Turn based | Real time |
|---|---|---|
| Who sets the pace | the player | the game |
| Main resource under pressure | attention to detail | attention and reflexes |
| Cheap to prototype on paper | yes | hardly |
| Risk | slow turns that nothing distinguishes | no time to decide, so choices become habits |

Metro Planner offers both: **N** advances one month and **P** lets the clock run. The rules are identical, but the loop
differs. Stepping invites planning; running invites watching and reacting. Offering the switch is kind, and it is cheap
when the simulation is a single function called once a month, as here (`tick_month`).

## Compulsion is not the same as interest

This part matters because you will have the power to keep people playing, and not every way of doing it is one you would
be proud of.

Loops can be built to hold people by schedules of reward rather than by anything learnt. Psychologists following B. F.
Skinner found that rewards given after an unpredictable number of responses produce especially persistent behaviour.
Slot machines work in this way, and some games borrow it. A designer can ask a plain question of each loop: *would your
player, knowing exactly how this works, still want it?* Chapter 15 returns to the subject.

## A review checklist

- What does the player know when the loop begins, and what is new when it ends?
- Where is the decision, and could a fixed habit replace it?
- How long is one turn of each loop? Time it; do not estimate.
- What carries over from one turn to the next (position, resources, knowledge)?
- What breaks the loop: a pause, an ending, a natural place to stop?

## Your next step

Time one turn of each of your loops with a watch, on paper if you have no program yet. Then answer the checklist above
for the shortest loop only. Getting that one right is real progress, and chapter 4 will help you fill it with choices.

## Further reading

- Raph Koster, *A Theory of Fun for Game Design*.
- Daniel Cook, "The Chemistry of Game Design" (Gamasutra, 2007).
- Robert Nystrom, *Game Programming Patterns*, chapter "Game Loop", for the machine's side.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
