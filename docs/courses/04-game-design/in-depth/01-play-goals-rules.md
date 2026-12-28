# In depth: play, goals, rules and challenge

[Back to chapter 1](../01-play-goals-rules.md) | [Course index](../README.md)

Welcome. In the chapter you met goals, rules and challenge in everyday words. Here you can take your time and look
underneath them. It is worth it, because a good question about your own game is often one that somebody has already
asked well. All of this is optional: read what catches your interest and come back for the rest.

## Four older answers to "what is a game?"

No definition of *game* has won general acceptance. You do not need to pick a winner. The ones below are worth knowing
because each draws your eye to something that the others pass over. Treat them as lenses rather than as laws: try each
on your own idea and keep what helps you.

| Author and work | What the account stresses | What it helps a designer to ask |
|---|---|---|
| Johan Huizinga, *Homo Ludens* (1938) | play is voluntary, set apart from ordinary life in time and place, and older than culture | where does my game begin and end? |
| Roger Caillois, *Les jeux et les hommes* (1958; in English *Man, Play and Games*) | four kinds of play and a scale from free to rule-bound | which kind of pleasure am I offering? |
| Bernard Suits, *The Grasshopper* (1978) | playing a game is a voluntary attempt to overcome unnecessary obstacles | which obstacle makes this worth doing? |
| Katie Salen and Eric Zimmerman, *Rules of Play* (2003) | a system with artificial conflict, defined by rules, with a quantifiable outcome | what are the parts, and how is the result counted? |

Huizinga's idea of a separate space for play is often called the *magic circle*. Huizinga uses the phrase only in
passing; it was Salen and Zimmerman who made it a term of game design. The circle is not watertight: money, reputation
and friendship cross it all the time, which is why gambling and competitive play raise questions that solitaire does not.

### Caillois' four kinds, tried on the repository

Caillois names *agon* (contest), *alea* (chance), *mimicry* (make-believe) and *ilinx* (vertigo, the thrill of losing
one's balance). He also places every game on a line between *paidia*, free and unruly play, and *ludus*, play with
elaborate rules.

| Game | Main kind | Also present |
|---|---|---|
| [Flip Fields](../../../games/types/board/reversi/flip-fields.md) | agon: a pure contest without chance | |
| [Lucky Reels](../../../games/types/casino/slot-machine/lucky-reels.md) | alea | a little agon against the target sum |
| [Twenty-One Table](../../../games/types/cards/blackjack/twentyone-table.md) | alea and agon together | |
| [HCM](../../../games/types/adventure/investigation/hcm.md) | mimicry: you are the investigator | agon against the clock |
| [Sunset Circuit](../../../games/types/racing/pseudo-3d/pseudo-3d-racing.md) | agon | a weak form of ilinx: speed |

The table is a judgement, not a measurement, and you may well disagree with a row. Look at the empty cells: if your idea
offers only one kind of pleasure, you know what you could add to change its character.

## Suits and the "unnecessary obstacle"

Suits' account explains something that a list of parts does not: why a rule that makes a task *harder* can make it
better. In Depot Shift the easiest way to move a crate onto a mark would be to pick it up. The rule that you may only
push is the game. Suits calls the player's willingness to accept such a rule for the sake of the activity the *lusory
attitude*. Philosophers have disputed the definition, for instance over professional players, who have reasons beyond
the game itself; as a design tool it survives those disputes well.

## Rules at three depths

Why bother splitting "the rules"? Because a problem in your game usually sits in one layer, and you repair each layer
differently. It helps to distinguish (following, loosely, Salen and Zimmerman, who speak of operational, constitutive
and implicit rules) between:

1. **Written rules**: what the manual tells the player. "A crate can be pushed but not pulled."
2. **The underlying system**: the formal structure, free of theme. Depot Shift is a search through positions on a small
   grid, with moves that cannot always be undone.
3. **Unwritten rules**: courtesy and habit. Do not look up the solution; do not take back a move in a two-player game
   unless the other agrees.

A program enforces only the first two. That is why a video game can be exact about things a board game leaves to the
players, and also why it cannot bend when bending would be kind.

## Where challenge comes from

The same goal can be hard for quite different reasons. It pays to name the reason before you "make it harder", because
the name tells you which number to change.

| Source of difficulty | Example here | What tunes it |
|---|---|---|
| Looking ahead | Depot Shift, Flip Fields | size of the board, depth of the computer player |
| Timing and dexterity | Ember Ledges, Orbit Pinball | speeds, window sizes, lives |
| Uncertainty | Twenty-One Table, Lucky Reels | odds, what is shown |
| Hidden information | Watershed Councils | how far units can see |
| Limited resource | HCM (minutes), Breakwater Ledger (fuel, days) | the budget |
| Knowledge and deduction | HCM | how many clues agree |

## Toys, puzzles, games, contests

The designer Chris Crawford, in *Chris Crawford on Game Design* (2003), separates these by a few questions: has it a
goal, has it an opponent, can the opponent be affected? The sorting below is in that spirit, not a quotation of his
scheme.

```mermaid
flowchart TD
    A["Something to play with"] --> B{"Has a goal?"}
    B -->|no| T["Toy"]
    B -->|yes| C{"Does anything react to you?"}
    C -->|no| P["Puzzle"]
    C -->|yes| D{"May you hinder the other side?"}
    D -->|no| R["Race or contest"]
    D -->|yes| G["Game in the narrow sense"]
```

Follow it from the top and you answer three questions: is there a goal, does something react to you, and may you get in
each other's way? By this narrow reading Depot Shift is a puzzle. This course uses *game* in the wide, everyday sense,
and so should you; the narrow sense is only a reminder that an opponent brings design problems of its own.

A toy can carry many games. The city in [Metro Planner](../../../games/types/simulation/city-builder/metro-planner.md)
behaves like a toy that has been given goals: each of its four cities asks for a population, and it can also be lost
through debt or dismissal. Will Wright described *SimCity* (1989) as more of a software toy than a game, which is the
same distinction seen from a maker's side.

## Winning, losing and the shape of an ending

The engines of this repository must report every ending to the [Tests
pane](../../../userManual.md#7-game-tests-tests-pane), which forces an honest list. Do try writing such a list for your
own game: an ending that you cannot name is usually one that you have not designed yet.

| Game | Endings in the engine |
|---|---|
| Cellar Chase, Starfall Guard, Ember Ledges | win, lose |
| Depot Shift | win only: you can be stuck, but the program never declares you beaten |
| Flip Fields | win, lose, draw, quit |
| Watershed Councils | conquest, prosperity, capital lost, year limit |
| HCM | win, three kinds of wrong answer, closing time |

Depot Shift is instructive. A crate in a corner makes the level unwinnable, yet the program says nothing; the player must
notice and use undo or reset. Declaring such positions is possible for the simple cases (a crate in a corner that is not
a mark) but not cheap in general. Whether silence is good design is a fair argument: it keeps the discovery with the
player, at the price of wasted moves.

## Your next step

Take your own idea and give it three lines: its main kind of play, its most important unnecessary obstacle, and every
way it can end. If one line is hard to write, you have found something good to think about. Then carry on to chapter 2
with that note beside you.

## Further reading

- Johan Huizinga, *Homo Ludens*.
- Roger Caillois, *Man, Play and Games*.
- Bernard Suits, *The Grasshopper: Games, Life and Utopia*.
- Katie Salen and Eric Zimmerman, *Rules of Play*.
- Jesper Juul, *Half-Real: Video Games between Real Rules and Fictional Worlds* (2005), which compares many definitions.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
