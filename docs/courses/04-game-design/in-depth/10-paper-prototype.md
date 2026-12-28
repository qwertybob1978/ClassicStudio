# In depth: paper prototypes

[Back to chapter 10](../10-paper-prototype.md) | [Course index](../README.md)

Welcome. Paper, dice and coins can answer questions in an afternoon that code would take weeks to answer. This page
shows how to do it honestly, with a real combat rule to practise on. It is optional, and quite good fun.

## A prototype is a question

Stephanie Houde and Charles Hill, in "What do Prototypes Prototype?" (1997), separate prototypes that explore the
**role** of a thing, its **look and feel**, and its **implementation**. Why does that matter to you? Each needs
different material, so first decide what you want to find out.

| Question | Cheapest prototype |
|---|---|
| Is the choice interesting? | paper, dice, coins |
| Does the economy run away? | a spreadsheet, or a small simulation |
| Is the jump pleasant? | code; change a table |
| Can the machine draw this many things? | a throwaway program on the target |
| Do players understand the screen? | drawings shown one at a time |

In interface design the paper method is old and well described, notably by Carolyn Snyder in *Paper Prototyping* (2003):
a person "plays the computer" and swaps drawn screens.

## Playing the computer honestly

The method fails when you help the player, which is very tempting. Keep to these rules of conduct:

- follow the written rules exactly; if they are silent, note it, decide, and keep the decision;
- do not explain unless the real game would;
- keep hidden information hidden (screen it with a folded card);
- note how long each turn takes you, since bookkeeping that tires a person may also be opaque to a player.

## Example: Watershed's combat on paper

The engine's combat has no dice, so you can run it by hand. Get a few coins and try it. The figures come from
[strategy_engine.h](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/strategy_engine.h) and the map data.

- Attack = the unit type's attack (guard 5, scout 1) + strength / 3, rounded down, + 2 with metalworking.
- Defence = the type's defence (guard 4, scout 2) + strength / 3 + terrain / 25, + 1 with metalworking.
- Terrain values: plain and meadow 0, wood 25, ridge 50.
- The attacker wins only if attack is **greater** than defence. The winner loses 2 strength (not below 1); a defender who
  holds also loses 2.

A fresh guard has strength 10, so it attacks with 8.

| Defending guard, strength 10 | Defence | Fresh guard attacks |
|---|---|---|
| plain | 7 | wins |
| wood | 8 | loses |
| ridge | 9 | loses |

On paper you discover within minutes what this table says: ground matters more than numbers, and a second attacker after
a repelled one succeeds, because the defender is weakened to strength 8 (defence on wood 4 + 2 + 1 = 7).

A deterministic rule like this can be computed by the player, which favours planning. Adding dice would make attacks
uncertain: more drama and less control. Paper is the right place to try both before changing code.

## Simulating instead of playing

When a question is about averages over many games, a few lines of code beat an evening of dice. That is how the odds on
the [chapter 4 page](04-choices.md) were found. The division of labour: **people** tell you what is confusing and what is
tense; **programs** tell you what is frequent.

## From paper to program

```mermaid
flowchart TD
    Q["Question"] --> B["Build the cheapest thing that can answer it"]
    B --> P["Play and observe"]
    P --> A{"Answered?"}
    A -->|no| B
    A -->|yes| K["Write down the answer"]
    K --> N{"Next doubt?"}
    N -->|yes| Q
    N -->|no| C["Build the game"]
```

Each time round the loop you remove one doubt. What you keep is the written answer; throw the prototype itself away,
because a prototype that becomes the foundation of your game brings all its shortcuts with it.

## What paper cannot tell you

Timing, reflex, sound, the readability of small pixels, and the tedium (or lack of it) that a computer removes by doing
the bookkeeping. Paper also hides one vice of programs: rules that the player cannot see. So when your program does the
sums, check that the screen shows why something happened.

## Your next step

Choose the one question about your game that worries you most and build the cheapest thing that can answer it. Give
yourself an hour. Whatever the answer is, you have moved forward, and chapter 11 moves on to how your game feels in the
hands.

## Further reading

- Carolyn Snyder, *Paper Prototyping* (2003).
- Tracy Fullerton, *Game Design Workshop*, on physical prototypes.
- Stephanie Houde and Charles Hill, "What do Prototypes Prototype?" (1997).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
