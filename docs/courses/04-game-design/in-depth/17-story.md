# In depth: story, dialogue and investigation

[Back to chapter 17](../17-story.md) | [Course index](../README.md)

Welcome. Stories in games are partly told and partly discovered, and your player does some of the telling. This page
covers clue design, time and small screens. Do not worry about spoilers: it gives away none of the answers of HCM.

## Kinds of narrative in games

Henry Jenkins, in "Game Design as Narrative Architecture" (2004), looks at games as designed spaces and names four ways
in which they carry stories. You can mix them, and knowing the names helps you choose on purpose:

| Kind | Meaning | Here |
|---|---|---|
| Evoked | draws on stories the player already knows | a museum, a lost wallet, a detective |
| Enacted | the player performs the events | walking the galleries |
| Embedded | facts placed in the world to be pieced together | clues and exhibit notes |
| Emergent | stories that arise from the rules | a last-minute dash before closing |

## Gates and graphs

An adventure is a graph of things that unlock other things. Draw yours: the drawing shows you bottlenecks and dead ends
before a player meets them.

```mermaid
flowchart TD
    S["Start"] --> A["Talk to a person"]
    A --> B["Locked topic opens"]
    S --> C["Read an exhibit"]
    C --> D["Note: what a machine accepts"]
    B --> E["Note: a fact about the medium"]
    D --> F["Attach medium to machine"]
    E --> F
```

This simplified plan, in the manner of HCM, has two separate lines of inquiry that meet at one final act, so a player
who is stuck on one can work on the other.

| Shape | Feel | Risk |
|---|---|---|
| chain | guided | one obstacle stops everything |
| branching tree | choice | much content, most unseen |
| branch and rejoin | choice that stays affordable | choices feel hollow |
| hub | freedom in order | pacing lost |
| web | investigation | hard to keep consistent |

Ron Gilbert's essay "Why Adventure Games Suck" (1989) argued against deaths without warning, against being stuck because
something was missed earlier, and against puzzles that make sense only backwards. It remains a good checklist.

## Designing clues

Writers of tabletop mysteries often follow the **three clue rule**, stated by Justin Alexander: for each conclusion you
want the players to reach, give at least three clues. HCM's manual applies the same idea: every case can be proved by at
least three independent clues for the medium and three for the computer, with 16 case-specific clues and nine neutral
ones per case.

Three routes mean that one missed detail does not end the game. Good clue sets:

- point to the answer together, not each alone;
- include **elimination** (what it cannot be), as the computers on show do;
- differ in kind: a person, a document, a physical detail;
- avoid one unlucky click losing the only copy.

## Time as a mechanic

HCM's `tuning` row gives 80 minutes, with travel 2, examine 2, talk 3, ask 1 and attach 2; reading the notebook is free.
Curiosity about all seven rooms does not fit into that budget, so the player must **form a hypothesis** and test it. This
turns reading into deduction. The single attempt at the end then asks for confidence. If topics were free, the best
strategy would be to read everything, and the game would be a search for text.

## Guessing

Some players will guess, and it is better to plan for it than to be surprised.

The case lists five media-and-computer pairs. With a free choice among several media and several computers, a pure guess
rarely succeeds, but a player who knows one half can guess the other with far better odds, and can simply try again from
the title. Cures: ask for more than one answer, make the clock short, or accept it: a guess that wins gives little
satisfaction, and players know it.

## Writing for small screens

| Constraint | Practice |
|---|---|
| about 40 columns | one idea per sentence |
| slow painting (seconds on the C64 edition) | few screen changes per step |
| translation and editing | keep all text in tables |
| skimming readers | put the fact first, colour of speech after |

Give people a voice with one habit each, and keep exhibits factual. HCM keeps its exhibit notes short and independently
worded and credits its source, a matter of rights as well as style (see the
[source note](../../../games/types/adventure/investigation/SOURCES.md)).

## Your next step

Choose one conclusion in your story and write three clues for it, each of a different kind. Give them to a friend one at
a time and see when they understand. It is a lovely moment. Chapter 18 helps you show all this on the screen.

## Further reading

- Henry Jenkins, "Game Design as Narrative Architecture".
- Emily Short, essays on interactive fiction and narrative design.
- Nick Montfort, *Twisty Little Passages: An Approach to Interactive Fiction* (2003).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
