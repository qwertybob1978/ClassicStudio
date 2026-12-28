# In depth: the concept, the fantasy and the audience

[Back to chapter 6](../06-concept.md) | [Course index](../README.md)

Welcome. A clear concept saves you from building the wrong thing, which is the most expensive mistake a designer can
make. Here you will find more ways to describe your idea, think about who it is for and test it cheaply. Use whatever
helps and skip the rest.

## Several forms of a pitch

The sentence *You are ..., and you ..., but ...* is one of many forms. Each answers a different listener, so choose the
one that fits the person in front of you, even when that person is yourself.

| Form | Shape | Good for | Weakness |
|---|---|---|---|
| Logline | role, action, obstacle | yourself; a team | says little about feel |
| High concept | "X meets Y" | a busy listener | borrows other games' meaning, and copies it |
| Player story | "In my last game I ..." | testing whether the fantasy produces stories | long |
| Pillars | three or four qualities the game must have | settling later arguments | can become slogans |
| Back of the box | title, three features, one picture | checking that there is something to show | rewards surface |

## Design pillars

Many studios write a few **pillars**: short statements that every feature must serve. A pillar helps you only if it can
reject something; "fun" rejects nothing, so it never settles an argument. For Lantern Reach one might propose, as an
illustration (these are not taken from its specification):

1. every trip is a bet: profit against danger;
2. readable with lines only, on a one-colour screen;
3. a whole game fits in one sitting.

Pillar 2 rejects filled, shaded ships; pillar 3 rejects a galaxy of a hundred ports.

## Fantasy and the rules that carry it

The **player fantasy** is kept or broken by rules, not by the introduction text. Try this check: list what your fantasy
promises and find the rule that keeps each promise.

| HCM: "I am investigating in a computer museum" | Rule that carries it |
|---|---|
| time is short | 80 minutes; moving, examining and talking cost 2 or 3 |
| people know things | some topics open only after you spoke to a person |
| I keep notes | the notebook, free to read |
| I must commit to a conclusion | one attempt at attaching a medium to a computer |
| facts matter | the exhibits state what each machine accepts |

Where a fantasy has no rule, players notice the gap: a "trader" who never has to choose a cargo is not trading.

## Audiences

"Who is it for?" matters because it settles many small decisions for you, and it has more useful answers than age and
sex. Two well-known models:

- **Bartle's player types** (1996), from players of multi-user dungeons: achievers, explorers, socializers and killers,
  placed on two axes (acting or interacting; with players or with the world). Richard Bartle described a particular kind
  of game; stretching the four types over all games goes beyond the original study.
- **Questionnaire-based models** such as Nick Yee's work on player motivation, and Quantic Foundry's profile built from
  it, which group motives like action, mastery, achievement, immersion and creativity from large surveys.

For a small project a plain description of one real person often serves better than a category: *my neighbour, who
likes crosswords, plays for a quarter of an hour, and does not know what WASD means*. That description settles the
controls, the length of a level and the need for on-screen help.

## Platform is part of the concept

The machine decides what your concept can promise, so it is kinder to yourself to check early. The repository records
where its ideas met limits:

| Game | Consequence |
|---|---|
| Orbit Pinball | not offered on the Commodore 64 or Apple II: physics and table need about 27 KB |
| Metro Planner | not offered on the Commodore 64/128 or Apple II for memory reasons |
| Sunset Circuit | a reduced renderer on slower machines; no Apple II edition |
| Lantern Reach | 8-bit machines left out: the perspective arithmetic is too slow |
| HCM | a compact Commodore 64 edition with one case instead of five |

HCM shows the most generous answer: the *investigation* is the concept and runs everywhere, while pictures and the
number of cases shrink to fit. Decide early which part of your concept is the core that every edition keeps.

## Testing a concept before building it

```mermaid
flowchart TD
    I["Idea"] --> S["Write one sentence"]
    S --> Q{"Can a listener say what you would do in it?"}
    Q -->|no| S
    Q -->|yes| P["Paper test of the main choice"]
    P --> R{"Is the choice interesting?"}
    R -->|no| I
    R -->|yes| D["Design document"]
```

Your idea has to pass two cheap gates before any code: a listener can tell what you would do in it, and the main choice
survives a paper test. An idea that fails here costs you an hour rather than a month.

A simple comparison table for several ideas scores each, say from 1 to 5, on: how well you understand the core loop,
whether you want to play it, how much content it needs, how risky the hardest technical part is. Do not add the scores
mechanically; use them to see which doubt each idea carries.

## Your next step

Say your one sentence aloud to somebody today and ask what they think they would be doing. Listen without correcting
them. Whatever they say, you will know more than before, and chapter 7 will help you fit the idea to a real machine.

## Further reading

- Tracy Fullerton, *Game Design Workshop*.
- Richard Bartle, "Hearts, Clubs, Diamonds, Spades: Players Who Suit MUDs" (1996).
- Scott Rogers, *Level Up! The Guide to Great Video Game Design*.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
