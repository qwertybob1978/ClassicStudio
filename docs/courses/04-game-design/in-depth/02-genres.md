# In depth: genres and archetypes

[Back to chapter 2](../02-genres.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## What a genre label is for

A genre is a promise to the player and a shorthand between makers. It is not a natural kind. Labels mix several
questions at once:

| Label | What it actually describes |
|---|---|
| shooter, platformer, puzzle | what the player does |
| strategy, simulation | what the player thinks about |
| first person, isometric, top-down | where the camera is |
| adventure, role-playing | how progress and character work |
| sports, racing | the subject |
| roguelike, "4X" | descent from particular ancestors |

Since the questions are independent, games combine them freely, and arguments about which box a game belongs in are
seldom worth having. The designer's question is narrower: *which expectations will my player bring?*

## A short history of the main families

Dates are of first publication or release, and the list is selective.

| Family | Landmarks |
|---|---|
| Space and arcade action | *Spacewar!* (1962, on the PDP-1); *Pong* (1972); *Space Invaders* (1978); *Asteroids* (1979) |
| Maze chase | *Pac-Man* (1980) |
| Platform | *Donkey Kong* (1981); *Super Mario Bros.* (1985) |
| Adventure | Crowther's *Colossal Cave Adventure* (mid-1970s), extended by Don Woods; *Zork*; the graphical adventures of Sierra and LucasArts in the 1980s |
| Role-playing on computers | dungeon games on the PLATO system in the 1970s; *Rogue* (about 1980); *Ultima* and *Wizardry* (1981) |
| Puzzle | *Sokoban* (early 1980s); *Tetris* (1980s) |
| Building and management | *Hamurabi* and its relatives on early time-sharing systems; *Utopia* (1981); *SimCity* (1989) |
| Strategy | *Empire* (1970s); *Civilization* (1991); *Dune II* (1992), a model for later real-time strategy |

The term **4X** (explore, expand, exploit, exterminate) is credited to the writer and designer Alan Emrich, in a 1993
preview of *Master of Orion*. The label therefore arrived long after many games that it now describes, which is typical:
genres are usually named once enough imitators exist to need a name. *Roguelike* and the once common "Doom clone"
show the same pattern, the second giving way to *first-person shooter*.

## Mechanics, dynamics, aesthetics

Robin Hunicke, Marc LeBlanc and Robert Zubek proposed the **MDA** model in a 2004 paper. It separates:

- **Mechanics**: the rules and data.
- **Dynamics**: the behaviour that appears when the rules run with a player.
- **Aesthetics**: the response the game evokes. The authors list sensation, fantasy, narrative, challenge, fellowship,
  discovery, expression and submission (play as pastime), and say the list is not complete.

```mermaid
flowchart LR
    M["Mechanics"] --> D["Dynamics"] --> A["Aesthetics"]
```

The arrow shows the direction in which a designer builds: rules give rise to behaviour, which gives rise to experience.
The player meets them in the opposite order, feeling first and understanding the rules last.

MDA explains why two games of one genre differ so much. Sunset Circuit and a racing simulator share a genre, but one aims
at sensation and light challenge and the other at mastery of a model. It also explains why copying the mechanics of a
successful game often fails to copy its appeal: the dynamics depend on numbers and on everything else around them.

## Verbs, and what hides behind them

The core verb is a good first handle, but it is worth asking what the verb is *applied to*, and at what rate.

| Game | Verb | Object | Decisions per minute, roughly |
|---|---|---|---|
| Starfall Guard | shoot | a moving formation | very many |
| Depot Shift | push | crates on a grid | a few good ones |
| Breakwater Ledger | trade | cargo between ports | a few |
| Watershed Councils | expand | towns and units | several per turn, unhurried |
| HCM | ask | people and exhibits | a few, each costing minutes |

The last column is an impression from the design, not a measurement. It is still the most useful number for predicting
who will enjoy a game, and it is what separates two games that share a verb.

## Archetypes as starting points

The project's local planning note on game type coverage (it is not published with the repository) maps game types to archetypes such as
`FIXED_ARCADE`, `PLATFORM`, `RACING_P3D` and `PINBALL`. An archetype here is an engineering thing as much as a design
thing: a loop, a way of moving, a data layout and editors that fit. This is why the engine headers say which archetype
they are.

Choosing an archetype close to your idea buys you a tested skeleton. The price is that its assumptions come along.
The maze engine moves actors at fixed pixel speeds and turns them only at cell centres; a game about slippery ice or
free movement would fight it at every step. Read the engine before you commit to it.

## Hybrids

Mixing genres works when the two loops feed each other, and fails when they merely take turns. A useful test:

1. Does the result of loop A change the choices in loop B?
2. Does the player ever wish to stay in A for the sake of B?
3. If you removed one loop, would the other still be a game?

[Lantern Reach](../../../games/types/simulation/space/lantern-reach.md) passes the first: what you carry (trade) decides
what a fight can cost you, and the danger of a destination decides whether its price is worth the trip. The design has
a long ancestry in space trading games, of which *Elite* (1984, David Braben and Ian Bell) is the best known. Lantern
Reach is an original game with its own content.

## Further reading

- Robin Hunicke, Marc LeBlanc and Robert Zubek, "MDA: A Formal Approach to Game Design and Game Research" (2004).
- Ernest Adams, *Fundamentals of Game Design*, which is organized partly by genre.
- Tracy Fullerton, *Game Design Workshop*.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
