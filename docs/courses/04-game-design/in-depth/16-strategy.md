# In depth: strategy, maps, fog and victory

[Back to chapter 16](../16-strategy.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## Lineage

War games for teaching officers appeared in Prussia in the early nineteenth century (*Kriegsspiel*). Hobby board war games
followed, with Avalon Hill's titles from the 1950s. On computers, *Empire* (1970s) joined exploration and conquest, and
*Civilization* (Sid Meier and Bruce Shelley, 1991) set the pattern that the 1993 label **4X** describes. Real time
strategy took shape with *Dune II* (1992).

## Intransitive relations

A relation is **transitive** if "A beats B, B beats C" means "A beats C". Strategy games avoid a single best unit with
**intransitive** circles, as in rock, paper, scissors.

```mermaid
flowchart LR
    R["Rock"] -->|beats| S["Scissors"]
    S -->|beats| P["Paper"]
    P -->|beats| R
```

The diagram shows a circle in which every choice beats one and loses to one.

In **game theory**, the best play in such a game is to mix: with equal stakes, each option one time in three, at random.
This is a **Nash equilibrium** (John Nash, about 1950): a set of strategies from which no player gains by changing alone.
The mix is found by making the opponent indifferent. If you raise the payoff for winning with rock, the equilibrium does
**not** simply make you play rock more often; it changes how often the *others* are played. That surprise is why balance by
intuition fails.

Depth comes when the circle is uneven and information partial: scouting tells you what the other has built.

## The map is a rule book

| Feature | Strategic effect |
|---|---|
| chokepoint | a few hold against many |
| open ground | numbers and speed count |
| rough terrain | slows; favours the defender |
| resources at the edges | forces expansion and exposes it |
| symmetry | fair, sometimes dull |

Symmetric maps give equal chances. Asymmetric maps and sides give character but must be tested for balance, by swapping
sides across many games.

## Watershed by the numbers

From the [engine](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/strategy_engine.h) and map data:

- A scout moves 3, a guard 2; wood and ridge cost 2 to enter, water cannot be entered.
- Each turn a town gains 1 food, 1 more on a meadow, 1 more after agriculture; 6 food adds a citizen (largest town 5).
- Each town yields its population in gold and in science; 9 science completes an advance.
- The rival recruits a guard every third year, and its guards walk the shortest route to your capital.
- Reaching the turn limit of 30 without a win counts as a loss.

The last two give the game its shape: an attack that comes on a schedule, and a deadline that forbids waiting it out. A
predictable opponent is a puzzle; players learn its timing. To make it a contest, vary the timing or let it react.

## Fog of war

The term comes from military writing associated with Carl von Clausewitz's observations on uncertainty in war. In a game,
hidden information:

- creates a reason to scout, giving cheap units a purpose;
- allows surprise and bluff (more in multiplayer);
- hides the size of the problem from the player, which can be tense or merely random.

Three states are usual: unexplored, explored but not now in sight, and visible. A computer opponent that reads hidden
squares is easier to write and feels unfair when noticed.

## Victory conditions

| Type | Effect on play |
|---|---|
| elimination | long mopping-up endings |
| take one key place | sharp finish, rush tactics |
| hold places or reach a level | rewards building |
| survive until a time | defence |
| points at a turn limit | guarantees an end |

Several conditions give choices, and each needs a way for the opponent to see it coming. Mars Conquest uses one per
mission (harvest, annihilate, survive, reach, headquarters), so the same units are used differently. Snowballing, where
the leader becomes unstoppable long before the formal end, is the common disease; cure it with upkeep, distance costs, or
a victory condition that ends the game once the result is clear.

## Further reading

- John Nash, "Equilibrium Points in n-Person Games" (1950).
- James F. Dunnigan, *Wargames Handbook*.
- George Skaff Elias, Richard Garfield and K. Robert Gutschera, *Characteristics of Games* (2012).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
