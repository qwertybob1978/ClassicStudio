# In depth: level design

[Back to chapter 12](../12-level-design.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## Teach, test, twist

Koichi Hayashida of Nintendo described (in a 2012 interview, among other places) a four-part plan used in the *Super
Mario* games, borrowed from the East Asian narrative form **kishotenketsu**: introduce an idea, develop it, give it a
twist, conclude. The course's teach, test, surprise is a close relative.

```mermaid
flowchart LR
    I["Introduce in safety"] --> D["Develop with risk"]
    D --> T["Twist: a new use"]
    T --> C["Conclude: show mastery"]
    C --> R["Rest, then the next idea"]
    R --> I
```

The diagram shows the life of one idea in four steps and a rest before the next one.

The first level of *Super Mario Bros.* is often analysed as teaching without text: the first enemy and the first blocks
are placed so that the natural first actions reveal the rules.

## A study of the Depot Shift pack

The figures below were computed for this page with a breadth-first search over the shipped `depot.cmdata`: the fewest
moves that solve each level, and the pushes in that solution.

| No. | Level | Crates | Fewest moves | Pushes |
|---|---|---|---|---|
| 1 | Crosswind | 2 | 9 | 2 |
| 2 | Side Door | 2 | 35 | 11 |
| 3 | Fork Lift | 3 | 18 | 8 |
| 4 | Loading Bay | 2 | 30 | 7 |
| 5 | Split Aisle | 2 | 29 | 6 |
| 6 | Back Office | 2 | 38 | 11 |
| 7 | Cross Docks | 3 | 42 | 13 |
| 8 | Tight Shelf | 3 | 40 | 14 |
| 9 | Night Shift | 3 | 44 | 14 |
| 10 | Long Haul | 3 | 68 | 16 |
| 11 | Cold Store | 3 | 64 | 21 |
| 12 | Final Audit | 4 | 58 | 20 |

Read the table as a designer:

- The curve rises, but not steadily: level 3 is shorter than level 2 although it has one more crate. A dip after a hard
  level is a rest.
- **Length is not difficulty.** A long walk can be easy, and a nine-move puzzle can be devious if the obvious move ruins
  it. Better indicators are the number of positions from which the level can no longer be solved, and how early a wrong
  move can be made. Only watching players settles it.
- The manual describes Back Office as the first level with three crates further on; in the data used here it has two, and
  Cross Docks is the first after Fork Lift with three. Check such statements against the data.

## Sokoban as a problem

Sokoban was designed by Hiroyuki Imabayashi and published by Thinking Rabbit in the early 1980s. It became a classic
test bed for computer search: deciding whether a position can be solved is **PSPACE-complete** (Joseph Culberson, 1997).
In plain words, no efficient method is known, and there are strong reasons to expect none. That is why the editor's
**Validate** button uses a *bounded* search and may answer "inconclusive". The boards are small (9 x 7), so the search is
quick in practice.

## Checking levels by program

| Game | Check | What it cannot see |
|---|---|---|
| Depot Shift | a shortest solution exists | whether it is fun or clear |
| Cellar Chase | every dot and lantern can be reached | whether the ghosts make it impossible or trivial |
| Ember Ledges | a test walks the hero to every gem and the door | whether the jumps feel fair |

Solvers are tools for the designer too. After an edit, compare the new shortest solution with what you intended: if it
is much shorter, the level has a back door.

## Space and movement

Level geometry is measured in the player's abilities. In Ember Ledges the jump reaches about 27 pixels, ledges are three
cells (24 pixels) apart and gaps at most two cells. Build such a **metrics sheet** before building levels: jump height
and length, safe fall, width of a corridor, sight distance. Then a change of `gravity` tells you which levels to recheck.

## Readability and flow of the eye

- Put the goal where it can be seen before the way to it is known.
- Use one look for one meaning: whatever kills looks alike.
- Guide with light, contrast and collectables; a row of dots is an arrow.
- In mazes, loops give escape routes. Cellar Chase's cellars have no dead ends, which the manual notes as important for
  play: a dead end with a chaser behind you offers no decision.

## Further reading

- Christopher W. Totten, *An Architectural Approach to Level Design*.
- Joseph Culberson, "Sokoban is PSPACE-complete" (University of Alberta technical report, 1997).
- Anna Anthropy, "Level Design Lesson: To the Right, Hold On Tight" (essay on the first Mario level).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
