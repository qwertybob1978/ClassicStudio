# 17. Black box design: classes, boundaries, tables, states: in depth

[Back to the chapter](../17-black-box.md) | [Course index](../README.md)

Specification-based techniques turn "what should happen" into a small set of cases with a reason for each. This page
adds rigour to the four of the chapter and introduces combinatorial testing.

## Equivalence partitioning

Divide each input domain into classes that the specification treats alike; take at least one value from each. Include
**invalid** classes, and test one invalid class at a time, so that one rejection does not hide another. Classes exist
for outputs too (every possible message), and for states of the environment (disc full).

The assumption "one value stands for all" is a hypothesis about the program. In `bj_value` the ranks come from
`card % BJ_RANKS`, so the suit is a second dimension: the chapter's test of card 13 samples it.

## Boundary value analysis

For an ordered class `1 to 64`:

| Variant | Values |
|---|---|
| two-value | 0, 1, 64, 65 |
| three-value | 0, 1, 2, 63, 64, 65 |

The second also catches `==` written where `<=` was meant. Look for boundaries that are not written in the
specification: 255 and 256 (one byte), 32767 and 32768 (16-bit signed `int`), the last column of the sheet, a string
that exactly fills its buffer. `bj_total` adds in an `unsigned char`; a hand large enough to pass 255 would wrap. The
rules of the game may make that impossible; a test or a comment should say why.

## Decision tables

Conditions as rows, rules as columns. For the result of a round:

| Condition | R1 | R2 | R3 | R4 | R5 |
|---|---|---|---|---|---|
| player over 21 | yes | no | no | no | no |
| dealer over 21 | - | yes | no | no | no |
| player total against dealer | - | - | higher | lower | equal |
| **result** | lose | win | win | lose | push |

A dash means the condition does not matter. In the engine of this repository a natural (21 with the first two cards) is
settled before this table applies, which calls for further columns. The full table of *n* yes-or-no conditions has 2 to
the power *n* columns; collapsing with dashes keeps it readable. Check that every combination matches exactly one column.

## State transition testing

```mermaid
stateDiagram-v2
  [*] --> Bet
  Bet --> Play : deal
  Bet --> Over : natural
  Play --> Play : hit under 21
  Play --> Over : stand or bust
  Over --> Bet : next round
  Over --> [*] : no money
```

The diagram is a simplified model of a round of a card game, not a description of every state in the engine.

Coverage levels, from weak to strong: every state; every valid transition (often called **0-switch**); every pair of
consecutive transitions (**1-switch**, a name from T. S. Chow's work of 1978). A **state table** (states against events)
exposes the empty cells: what happens on "hit" while betting? Those *invalid* events deserve tests.

## Combinatorial testing

Three displays, two processors and two sound devices give 12 configurations. **Pairwise** testing covers every pair of
values at least once:

| Case | Display | Processor | Sound |
|---|---|---|---|
| 1 | Hercules | 8088 | none |
| 2 | Hercules | 386 | Sound Blaster |
| 3 | CGA | 8088 | Sound Blaster |
| 4 | CGA | 386 | none |
| 5 | VGA | 8088 | none |
| 6 | VGA | 386 | Sound Blaster |

Six cases instead of twelve; the saving grows quickly with more factors. Research by D. Richard Kuhn and colleagues at
NIST on fault data found that most failures were triggered by one or two interacting factors, and very few by more than
about six. Pairwise is not a guarantee: a fault needing Hercules **and** 8088 **and** a sound card is not in this set.
Real matrices have impossible combinations, which tools such as PICT can express as constraints.

## Classification trees and use case tests

Grochtmann and Grimm's **classification tree method** draws inputs as a tree of aspects and classes and then picks
combinations. **Use case testing** follows a main scenario and each extension.

## Further reading

- Lee Copeland, *A Practitioner's Guide to Software Test Design*.
- D. Richard Kuhn, Raghu Kacker and Yu Lei, *Introduction to Combinatorial Testing*.
- ISO/IEC/IEEE 29119-4 (test techniques).

[Previous in depth](16-levels-types.md) | [Back to the chapter](../17-black-box.md) | [Course index](../README.md) | [Next in depth](18-white-box.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
