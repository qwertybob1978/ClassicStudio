# 27. Test design and coverage: in depth

[Back to the chapter](../27-test-design.md)

Welcome! You can already choose good test cases. Here you find more techniques, finer measures of coverage and a
sensible warning about what they mean.

## Black-box techniques

Each technique is a way to find cases you would otherwise miss, so keep the list at hand when you feel you have tested
enough.

| Technique | Idea |
|---|---|
| equivalence partitioning | one value from each class of like inputs |
| boundary value analysis | values at and beside each edge |
| decision table | every meaningful combination of conditions |
| state transition | every state and event |
| pairwise | every pair of parameter values, not every combination |

## Coverage measures

Why are there several? Each one asks a stricter question than the one before:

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

## Your next step

Pick one technique you have not used and apply it to one function. Very often it finds a case you had not thought of.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
