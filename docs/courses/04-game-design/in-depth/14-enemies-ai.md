# In depth: enemies and simple artificial intelligence

[Back to chapter 14](../14-enemies-ai.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## The classic study: four ghosts

*Pac-Man* (Namco, 1980; designed by Toru Iwatani) is the best documented example of character from simple rules. Each
ghost steers, at every junction, towards a **target tile**, and only the target differs. The account below follows Jamey
Pittman's *Pac-Man Dossier*, a detailed analysis of the arcade machine.

| Ghost | Target while chasing |
|---|---|
| Blinky (red) | the player's tile |
| Pinky (pink) | four tiles ahead of the player |
| Inky (cyan) | a point found from the tile two ahead of the player and Blinky's position |
| Clyde (orange) | the player, but its own corner when closer than about eight tiles |

In addition the ghosts alternate between chasing and **scattering** to their corners, on a timer, which gives the player
waves of pressure and relief. They may not turn back except at such a change of mode.

## What Cellar Chase actually does

The engine takes a different and simpler route, and it is worth reading
[maze_engine.h](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/maze_engine.h) to see it.

- A breadth-first search spreads outwards from the keeper and writes, in every floor cell, the number of steps to the
  keeper. It does 24 cells a frame and keeps the last finished map while building the next.
- At a junction a ghost looks at the neighbouring cells and takes the smallest number.
- The first ghost does only that. The second takes a random open way (not back) at about one junction in four.
- Frightened ghosts choose at random and move at half speed.

Note two differences from descriptions you may meet. There is no "four tiles ahead" rule in this engine, and the first
ghost, as written, may turn back if the shortest way lies behind it: the neighbour behind is considered for the best
distance. The manual (and the chapter) describe the behaviour a little differently; when a description and an engine
disagree, the engine is what the player meets. Predicting an enemy starts with reading its code.

```mermaid
flowchart TD
    A["At a cell centre"] --> B{"Frightened or no map yet?"}
    B -->|yes| R["Random open way"]
    B -->|no| C{"Second ghost and one in four?"}
    C -->|yes| R
    C -->|no| S["Neighbour with fewest steps"]
```

The diagram shows the whole mind of a ghost: two questions and two actions.

## Path finding

| Method | Idea | Use |
|---|---|---|
| Greedy | step towards the target by straight distance | cheap; gets stuck behind walls, which can be charming |
| Breadth first | explore in rings; first arrival is shortest | equal step costs; one map serves all chasers |
| Dijkstra (1959) | explore by total cost | varying terrain |
| A* (Hart, Nilsson and Raphael, 1968) | Dijkstra plus an estimate of the distance left | one unit to one goal |
| Flow field | store a direction in each cell | many units to one goal |

Mars Conquest uses the last: its [mars_flow.h](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/mars_flow.h)
spreads from a destination, stores a two-bit direction per cell, and is spread over several frames.

## Choosing actions

| Structure | Shape | Good for |
|---|---|---|
| Rules (if, then) | a list in priority order | a few behaviours |
| Finite state machine | states and transitions | patrol, chase, flee |
| Behaviour tree | a tree of tests and actions | many behaviours; popularized by *Halo 2* (2004) |
| Utility | score each action, take the best | strategy |
| Search | look ahead | board games |

The [Ceres Syndicate](../../../games/types/strategy/rts/mars-conquest.md) is a priority list: keep the base and
harvesters up, gather, attack in waves, answer attacks, pull damaged units back. It pays the same costs as the player,
and the manual notes that it knows where you landed, because the landing beacon is public.

## Board games: minimax

Flip Fields on medium and hard runs **negamax with alpha-beta cuts**: try each move, let the opponent answer as well as it
can, and abandon a line as soon as it cannot matter. The position is scored from the weight of the squares held: in the
shipped rules a corner is 25, the diagonal neighbour of a corner -12, its edge neighbours -5, other edge squares 4 and
the rest 1. The depth is two or three plies, capped at two on 8-bit machines.

Why is "flip the most now" weak? Discs can be flipped back; squares that can never be flipped (corners, and lines
anchored to them) matter more. Stronger programs also value **mobility**, the number of moves available, which this
evaluation does not count: a clear experiment. For context, Michael Buro's program *Logistello* beat the world champion
6 to 0 in 1997, and a 2023 preprint by Hiroki Takizawa reports a computer proof that perfect play draws. Reversi dates
from the 1880s; the Othello trademark and rules of play were popularized by Goro Hasegawa from the 1970s.

## Believable is not optimal

Players read intention into motion. Help them: show what an enemy has noticed, let it hesitate before it strikes, give
each kind one habit. An enemy that cheats (sees through walls, moves faster than shown) may be needed for challenge, but
is resented when discovered.

## Further reading

- Ian Millington, *AI for Games*.
- Jamey Pittman, *The Pac-Man Dossier*.
- Robert Nystrom, *Game Programming Patterns*, chapter "State".

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
