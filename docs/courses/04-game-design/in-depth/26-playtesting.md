# In depth: playtesting

[Back to chapter 26](../26-playtesting.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## What a test can and cannot show

| Aim | Method | Sample needed |
|---|---|---|
| find confusing things | watch and listen | few |
| compare two designs | the same tasks, measured | many more |
| estimate how many finish | logs of real players | many |

A small test **finds problems**. It does not measure how common they are.

## The "five users" rule, with its conditions

Jakob Nielsen and Thomas Landauer (1993) modelled the share of problems found by n testers as `1 - (1 - L)^n`, where L is
the chance that one tester meets a given problem. With the average L of their data, 31 %, five testers find about 85 %.

| Testers | L = 0.10 | L = 0.31 | L = 0.50 |
|---|---|---|---|
| 1 | 10 % | 31 % | 50 % |
| 3 | 27 % | 67 % | 88 % |
| 5 | 41 % | 84 % | 97 % |
| 10 | 65 % | 98 % | 100 % |

(Computed from the formula.) A rare problem (L = 0.10) is missed more often than not by five people. Laura Faulkner
(2003) drew many random groups of five from a study of sixty users: on average they found about 85 %, but single groups
ranged far lower, down to little more than half. The practical rule is **test a few, fix, test again** with new people.

## Thinking aloud

Ask testers to say what they are thinking. Ericsson and Simon's work on verbal reports (*Protocol Analysis*) is the
usual foundation; in practice people fall silent when play gets hard, which is itself a finding. Prompt neutrally ("what
are you thinking?"), never "did you see the button?".

## A session plan

```mermaid
sequenceDiagram
    participant F as Facilitator
    participant T as Tester
    participant N as Notes
    F->>T: explain that the game is tested, not you
    T->>F: plays and thinks aloud
    F->>N: time, action, words
    T->>F: stops or finishes
    F->>T: open questions
    F->>N: sort and count
```

The diagram shows one session: a short introduction, silent observation with notes, then questions.

| Note column | Example |
|---|---|
| time | 2:10 |
| what happened | pushed a crate into a corner, kept playing |
| quote or gesture | "why can't I pull it?" |
| severity | blocks, delays, annoys, or cosmetic |

Separate **observation** from **interpretation** from **remedy**, in that order. Testers are good at finding where it hurts
and often wrong about the cure.

## Questions worth asking

- Tell me what the game wants you to do.
- When were you unsure?
- What did you expect to happen then?
- What would you tell a friend it is?

Avoid "did you like it?" and "would you buy it?": politeness answers them.

## Care for testers

Say what is recorded and why, ask permission, let people stop at any time, and keep names apart from notes. With children,
ask parents. These are ethical duties and, where personal data is kept, often legal ones.

## Automated play

The [Tests pane](../../../userManual.md#7-game-tests-tests-pane) replays key scripts and checks endings. It guards against
regressions: an ending that can no longer be reached. It cannot report boredom or confusion. Use both, and turn each
reproducible fault that a person finds into a script.

## Further reading

- Jakob Nielsen and Thomas K. Landauer, "A mathematical model of the finding of usability problems" (1993).
- Laura Faulkner, "Beyond the five-user assumption" (2003).
- Steve Krug, *Rocket Surgery Made Easy* (2010).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
