# 10. Traceability: in depth

[Back to the chapter](../10-traceability.md) | [Course index](../README.md)

Welcome. Traceability can sound like paperwork. It becomes interesting on the day something changes and you need to
know what else to touch. Here you will see how to get that answer cheaply.

## Directions and kinds

Each direction answers a different question, so it pays to know which question you are asking.

Gotel and Finkelstein's 1994 analysis of the traceability problem separated **pre-requirements** traceability (from a
requirement back to its sources: people, documents, decisions) from **post-requirements** traceability (forward to
design, code and tests). The second is what tools usually support; the first is what you miss when someone asks "why on
earth do we do this?".

- **Forward**: requirement to test. Answers "is everything checked?"
- **Backward**: code or test to requirement. Answers "why does this exist?"
- **Horizontal**: between items of one level, such as a requirement that depends on another.

```mermaid
flowchart LR
  source[Interview] --> req[R5: at most 64]
  req --> design[Fixed buffer]
  design --> code[SS_MEDIAN_MAX]
  req --> test64[Test: 64 works]
  req --> test65[Test: 65 fails]
  test65 --> result[Result on a version]
```

The diagram shows the links of one requirement: back to its source, forward to design, code, two tests and a result.

## Reading a matrix for gaps

A requirement-by-test matrix shows problems at a glance:

- an **empty row**: an untested requirement;
- an **empty column**: a test with no stated reason (a missing requirement, or a test to delete);
- a **crowded row**: a requirement that is perhaps several requirements;
- a **crowded column**: one test that checks many things, whose failure says little.

A link does not prove adequacy. R5 is linked to "a test" even if only 10 numbers are tried. Coverage of requirements is
a floor, not a judgement.

## Keeping links where the work is

A separate spreadsheet drifts. Cheaper ways:

- Put the identifier in the **test name**: `check("R5 65 numbers fail", ...)`, as the chapter 21 test does.
- Put it in a **code comment** where the code would otherwise puzzle: `#define SS_MEDIAN_MAX 64 /* requirement R5 */`.
- Put it in the **commit message**.
- Generate the matrix from those with a script.

For example, in a shell with `git` this lists the places that mention one requirement:

```text
git grep -n -w "R5" -- "*.c" "*.h" "*.md"
git log --oneline --grep "R5"
```

Give identifiers a project prefix (`MED-R5`) when there is more than one set, so that the search stays clean.

## Regulated work

Why is it so strict here? Because people's safety depends on showing, and not only saying, that each need was built and
checked.

Safety standards typically demand **bidirectional** traceability and evidence that it was checked. In avionics, DO-178C
asks for trace data linking system requirements, high-level requirements, low-level requirements, source code and tests;
tools used to produce or check such evidence may themselves need qualification. Similar demands appear in medical
(IEC 62304) and automotive (ISO 26262) work. Unexplained code, code that traces to nothing, is a finding there.

## Impact analysis: a worked example

R5 changes from 64 to 128. Follow the links:

1. Requirement text and any acceptance criterion naming 64.
2. Design note: stack use doubles (with 8-byte numbers, from 512 to 1024 bytes per call).
3. Code: the constant.
4. Tests: 64 and 65 become 128 and 129; the loop that fills the column too.
5. Manual text and the formula reference.
6. Risk table: the stack risk of chapter 12 rises; test on the smallest target again.

Without the links, items 5 and 6 are the ones usually forgotten.

## Costs and trade-offs

Each link must be maintained; a wrong link is worse than none because it is trusted. Cost grows roughly with the number
of requirements multiplied by the number of artefact kinds linked. For a game jam: nothing. For a small product: test
names. For a certified device: tool support and review of the links.

## Further reading

- Orlena Gotel and Anthony Finkelstein, "An Analysis of the Requirements Traceability Problem" (1994).
- Karl Wiegers and Joy Beatty, *Software Requirements*, on traceability and change control.
- Jane Cleland-Huang and others (editors), *Software and Systems Traceability*.

## Your next step

Put one requirement identifier in one test name today, then search for it. You have just built your first trace, and it
will not drift away from the code.

[Previous in depth](09-user-stories.md) | [Back to the chapter](../10-traceability.md) | [Course index](../README.md) | [Next in depth](11-design-documents.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
