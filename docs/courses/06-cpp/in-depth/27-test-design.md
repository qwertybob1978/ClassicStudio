# 27. Test design and coverage: in depth

[Back to the chapter](../27-test-design.md) | Reference material for advanced readers.

## Black-box techniques

| Technique | Idea |
|---|---|
| equivalence partitioning | one value from each class of like inputs |
| boundary value analysis | values at and beside each edge |
| decision table | every meaningful combination of conditions |
| state transition | every state and event |
| pairwise | every pair of parameter values, not every combination |

## Coverage measures

| Measure | Asks |
|---|---|
| statement | did every statement run? |
| branch | was every decision both true and false? |
| condition | was every part of a decision both true and false? |
| MC/DC | did each condition independently change the outcome? |

Modified condition/decision coverage is required for the most critical airborne software under the DO-178 guidance. Full
**path** coverage is usually impossible, since loops give unboundedly many paths.

## What coverage cannot say

It reports execution, not verification, and cannot show missing code. Dijkstra observed, in words to this effect, that
testing can show the presence of faults but never their absence.

## Using `gcov`

Compile and link with `--coverage`; running the program writes counts, and `gcov` turns them into an annotated listing.
The names of the data files depend on the compiler version. Optimization can move or remove lines, so measure with `-O0`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
