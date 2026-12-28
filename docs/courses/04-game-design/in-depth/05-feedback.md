# In depth: feedback

[Back to chapter 5](../05-feedback.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## Two meanings of one word

*Feedback* means two things in game design, and confusing them causes muddled talk.

1. **Information feedback**: what the game shows and plays so that the player knows what happened (the subject of the
   chapter).
2. **Feedback loops** in the sense of control theory: the result of an action changes the conditions of the next one.

### Loops that reinforce and loops that correct

| Kind | Effect | Example |
|---|---|---|
| Positive (reinforcing) | success breeds success; games end decisively, sometimes too early | Watershed: more towns give more gold, which buys more units |
| Negative (balancing) | success makes further success harder; games stay close | Starfall Guard: see below |

```mermaid
flowchart LR
    A["More towns"] --> B["More gold and science"]
    B --> C["Stronger army"]
    C --> A
```

The diagram shows a reinforcing loop in Watershed Councils: towns pay for the units that protect and extend them.

Starfall Guard has a loop that works against the successful player: each invader shot makes the rest march faster.
In the engine the delay between steps is `step_base + alive / 2 - haste`, never below 2. In wave 1 that is 19 frames with
all 32 invaders and 3 frames with one. Success therefore raises the difficulty within a wave, a balancing loop that
gives every wave a climax. In the original *Space Invaders* (1978) the speed-up is generally reported to have arisen from
the hardware, which drew fewer invaders faster, and to have been kept because it played well.

Board game designers often add negative loops on purpose, so that the player who falls behind is not lost.

## Latency

A response has to arrive soon enough to feel caused by the player. Figures from usability research, popularized by Jakob
Nielsen after earlier work by Robert Miller (1968), are about **0.1 second** for "instantaneous" and **1 second** before
the flow of thought is broken. Action games are more demanding than office software.

On a small machine the chain is visible:

```mermaid
sequenceDiagram
    participant H as Hand
    participant K as Keyboard
    participant G as Game
    participant S as Screen
    H->>K: press
    K->>G: code, at the next poll
    G->>G: update at the next tick
    G->>S: draw
    S->>H: seen at the next refresh
```

The diagram shows that a key press waits three times: for the program to look, for the update to run and for the screen
to be redrawn. At 50 pictures a second each wait is up to 20 ms. At the few pictures a second of the Commodore 64 edition
of Sunset Circuit, the picture alone can take a fifth of a second or more, which changes what a fair corner looks like.

## Game feel and "juice"

Steve Swink's *Game Feel* (2008) studies the sensation of controlling something: input, response, context, and the
polish that sells it (particles, shake, sound). Martin Jonasson and Petri Purho's talk "Juice it or lose it" (2012)
showed a plain bat-and-ball game transformed by such additions without any change of rules.

| Technique | Cost on a retro machine | Cheap substitute |
|---|---|---|
| screen shake | scrolling hardware or a full redraw | flash the border (one register on the C64 and on many others) |
| particles | many sprites | two or three frames of a "burst" tile, as Starfall Guard does |
| hit pause | free: skip a few updates | |
| palette flash | free on palette machines | invert a 1-bit area |
| sound | a voice | vary the pitch with the event |

Juice can also hide information. If every event flashes, no event stands out. Rank events: what the player must react to
gets the strongest signal.

## Sound as information

Sound reaches a player who looks elsewhere. Useful conventions, none of them laws:

- rising pitch for gain, falling for loss (Cellar Chase: rising sweep for the lantern, falling sweep when caught);
- short for frequent events, long only for rare ones;
- a distinct timbre for a warning (the saucer's warble);
- the same event always sounds the same.

On machines with few voices, effects and music compete. The repository's answer is a
[voice budget](../../../developerManual.md#music-and-voice-budget): the Amiga editions keep one channel for effects, and
Cellar Chase plays its dot blip only where there is a spare voice.

## Accessibility

No event should depend on one sense. Provide a picture for every sound and, where possible, a sound for every important
picture. Avoid rapid full-screen flashing: the web accessibility guidelines (WCAG) set a limit of no more than three
flashes in any one second, because flashing can provoke seizures in some people.

## A feedback audit

Make a table with one row per event: what changes in the rules, what is seen, what is heard, when it appears, and how it
differs from its nearest neighbour. Gaps in the table are bugs in the design. An engine that reports events as values,
as the pinball engine does with `pin_sfx`, makes the audit easy, because the list of events is in one place.

## Further reading

- Steve Swink, *Game Feel*.
- Jakob Nielsen, *Usability Engineering* (1993).
- Ernest Adams and Joris Dormans, *Game Mechanics: Advanced Game Design* (2012), on feedback loops in rules.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
