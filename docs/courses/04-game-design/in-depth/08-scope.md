# In depth: scope

[Back to chapter 8](../08-scope.md) | [Course index](../README.md)

Welcome. Nearly every game project grows bigger than planned, so if yours does, you are not doing anything unusual. This
page gives you words, simple sums and a cut list to stay in charge of it. It is all extra, and well worth a look before
your first big plan.

## Words the industry uses

You will meet these words in articles and job adverts. The last column is there so that you can use them without being
misled by them.

| Term | Meaning | Risk in using it |
|---|---|---|
| Minimum viable product | the smallest thing that can be given to users to learn something (popularized by Eric Ries, *The Lean Startup*, 2011) | taken to mean "shoddy first release" |
| Vertical slice | one short part of the game at final quality in every layer | expensive; proves quality, not that the whole is affordable |
| Horizontal slice | all screens and systems, roughly | proves shape, not feel |
| MoSCoW | must, should, could, will not (this time); associated with Dai Clegg and the DSDM method | everything drifts into "must" |
| Scope creep | growth of the promise without growth of the time | it arrives in small, reasonable pieces |

## The triangle

Scope, time and resources constrain each other, and quality suffers when all three are fixed and unrealistic. A hobby
project has a nearly fixed resource (your evenings) and a soft date, so **scope** is the only control that you can
honestly turn.

## Estimating

Do not feel bad if your estimates run short. People underestimate the time their own tasks take, even when they know
that similar tasks overran; Kahneman and Tversky called this the **planning fallacy**. Two defences:

- **Outside view**: how long did the last comparable thing take? Not: how long should this take?
- **Three points**: note an optimistic (a), likely (m) and pessimistic (b) figure. The common PERT rule of thumb for a
  single value is `(a + 4m + b) / 6`. For a task with a = 2 h, m = 4 h, b = 12 h it gives 5 h, above the "likely" 4.

## Content multiplies

Features are often cheaper than content, and this surprises many people. You write a system once, but you must make,
test and look after each level, enemy and line of text.

```mermaid
flowchart LR
    F["One new enemy type"] --> A["art"]
    F --> S["sound"]
    F --> R["rules"]
    F --> L["levels that use it"]
    F --> T["tests and tuning"]
    A --> P["one-colour and other editions"]
```

Follow each arrow before you say yes to "just one more enemy": it brings work in five places, and new art for each kind
of screen.

The repository's scale gives a sense of it: Depot Shift has 12 levels, Starfall Guard 10 waves, Ember Ledges 6 screens,
Cellar Chase 3 cellars, HCM 5 cases with 16 case-specific clues each. None is large, and each is a complete game.

## A cut list that works

Write your cuts **before** you need them, in the order in which you will make them, and say what each saves. Why so
early? Because it is much easier to decide calmly than in the last week.

| Order | Cut | What still works |
|---|---|---|
| 1 | music | effects |
| 2 | the third level set | two sets |
| 3 | second enemy behaviour | one behaviour, two speeds |
| 4 | graphics edition on a second machine | the first machine |

(An illustration for a maze game, not a plan from the repository.) Cuts should remove whole things. Half-finished
features cost testing time and give nothing.

## Features that are dearer than they look

| Feature | Hidden cost |
|---|---|
| saving | file handling on each platform, broken or old files, testing |
| undo | the state must be copyable; Depot Shift keeps up to 64 moves |
| two players over a cable | both sides must compute identically; timeouts; cables to test |
| difficulty settings | every level must be balanced for every setting |
| translation | longer texts, other characters, screens laid out again |

Mars Conquest is a warning and a lesson about change: its manual says that battles saved by an earlier version cannot be
loaded, and that projects from the two-mission version no longer build. Growth after release has a price paid by users.

## Out of scope as a feature of the document

The specifications in [docs/game-specs](../../../game-specs/lantern-reach.md) list what will not be done. Such a list
has three uses: it stops the same discussion from recurring, it tells testers what is not a fault, and it lets you say
"yes, later" without promising.

## When to stop

Signs that the smallest complete version exists: a stranger can start, understand, finish or fail, and start again
without help from you. Everything after that is improvement, and can be released in steps.

## Your next step

Make your own cut list with three entries. Then circle the smallest version that a stranger could start, finish and
enjoy. That circle is your first goal, and reaching it is a fine thing. In chapter 9 you will write it down.

## Further reading

- Jason Schreier, *Blood, Sweat, and Pixels* (2017): accounts of how projects overran.
- Frederick P. Brooks, *The Mythical Man-Month* (1975).
- Steve McConnell, *Software Estimation: Demystifying the Black Art* (2006).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
