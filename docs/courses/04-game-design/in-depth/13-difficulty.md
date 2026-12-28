# In depth: difficulty and progression

[Back to chapter 13](../13-difficulty.md) | [Course index](../README.md)

Welcome. Finding the right difficulty is hard for every designer, partly because you become the best player of your own
game. This page gives you ideas and real wave data to think with. You can skip it and still finish the course.

## Flow

Mihaly Csikszentmihalyi's *Flow* (1990) describes a state of absorbed attention that tends to arise when a task has
clear goals, immediate feedback, and a challenge matched to the person's skill. Too hard brings anxiety; too easy,
boredom. Jenova Chen's thesis "Flow in Games" (2006) applied the model to game design. It is useful to you because it
explains why one level can bore one person and defeat another.

```mermaid
flowchart TD
    S["Challenge compared with skill"] --> H["Much higher: anxiety"]
    S --> M["Close, slightly above: absorption"]
    S --> L["Much lower: boredom"]
    M --> G["Skill grows"]
    G --> N["So the challenge must grow too"]
```

Look at the bottom of the chart to see why your game must progress: play raises skill, so yesterday's good match becomes
today's boredom. Flow is a helpful picture, not a measuring instrument; people also enjoy frustration that pays off and
easy play that relaxes.

A good curve is usually a **saw tooth**: a rise, a release, a rise from a slightly higher floor.

## The waves of Starfall Guard as data

From `waves` in [arcade.cmdata](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/arcade.cmdata). "Hits" counts
armoured invaders twice. "Step delay" is the number of frames between marches at the start of the wave, from the engine's
formula `3 + alive / 2 - haste` (at least 2). "Pace" is the shortest wait between bombs, in frames; the engine adds up to
23 at random.

| Wave | Invaders | Hits | Rows lower | Step delay | Pace |
|---|---|---|---|---|---|
| 1 | 32 | 32 | 0 | 19 | 32 |
| 2 | 16 | 16 | 1 | 10 | 26 |
| 3 | 20 | 20 | 1 | 11 | 22 |
| 4 | 26 | 34 | 2 | 14 | 18 |
| 5 | 24 | 24 | 2 | 12 | 16 |
| 6 | 24 | 32 | 3 | 12 | 14 |
| 7 | 20 | 28 | 2 | 10 | 14 |
| 8 | 32 | 48 | 3 | 15 | 12 |
| 9 | 32 | 48 | 3 | 15 | 12 |
| 10 | 32 | 52 | 4 | 14 | 10 |

No single column rises steadily, and you can learn from that. Wave 2 is fast and low but has half the targets. Wave 7
eases the number of hits before the final three. Bomb pace tightens almost without pause. Difficulty is a
**combination**, and a designer who turns every knob at once cannot tell which one hurt.

## Ways to make things harder

| Means | Fairness |
|---|---|
| less time to react | fair while the reaction is humanly possible |
| more things at once | fair if each can be seen |
| less margin (smaller targets, fewer lives) | fair, but repetitive |
| new behaviour | fair if introduced safely |
| better opponent | fair if it follows the same rules |
| hidden information, unannounced attacks | often felt as unfair |

Here is a test worth remembering: a failure feels fair when your player can say afterwards what they could have done.

## Difficulty options and adaptation

| Approach | Example | Gain | Danger |
|---|---|---|---|
| Chosen levels | Flip Fields: easy, medium, hard | player in control | player guesses wrongly at the start |
| Order of play | Mars Conquest missions; Metro cities with more disasters | curve built in | a wall stops everyone there |
| Implicit choice | taking a risky route for more points | self-tuning | must be visible |
| Dynamic adjustment | the game watches and changes | no menu | can be noticed, exploited, or resented |

Adaptive methods are used commercially; *Left 4 Dead* (2008) is known for its "AI Director", which paces the arrival of
enemies according to how the team is doing. Racing games often use **rubber banding**, speeding up rivals that fall
behind, which players frequently dislike once they see through it. On a small game prefer visible choices, and keep the
simulation deterministic so that tests still work.

Lantern Reach has a mild built-in escalation: raiders shoot straighter with every one you destroy, up to twenty. It is a
balancing loop against the strengthening player.

## Measuring difficulty

You do not need special tools. With testers, record per level: attempts before success, where lives are lost, where
people stop. With a program, a scripted player or bot can show that a level is possible (the pinball tests use a flipper
bot), but not that people find it pleasant. Plot attempts against level; a spike is a level to look at, and often the
cause is a lesson that was never taught.

## Your next step

Play your hardest level with your weaker hand, or ask someone new to try it, and note where they stop. Change one number
only, then try again. Small careful steps work best. Chapter 14 adds opponents to the picture.

## Further reading

- Mihaly Csikszentmihalyi, *Flow: The Psychology of Optimal Experience*.
- Jesper Juul, *The Art of Failure* (2013).
- Michael Booth, "The AI Systems of Left 4 Dead" (presentation, 2009).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
