# 3. The V-Model: levels of specification and test: in depth

[Back to the chapter](../03-v-model.md) | [Course index](../README.md)

The V is a picture of a simple idea: every statement of intent should have a planned way of checking it. This page
covers its origins, the published process models behind the name, and how to use it without turning it into a waterfall.

## Origins and variants

V-shaped diagrams appeared independently in several places. Boehm used a V-shaped picture of verification and validation
around 1979; Paul Rook published one in the 1980s; in systems engineering, Kevin Forsberg and Harold Mooz presented the
"Vee" at the start of the 1990s. In Germany the federal defence and interior administrations developed the **V-Modell**:
versions 92 and 97, then **V-Modell XT** (2005), where XT stands for *extreme tailoring*. The XT is far more than a V: it
defines work products, roles, activities and decision points, and rules for choosing which of them a given project
needs. It is maintained for German public-sector IT projects.

Do not confuse the two: *the V-model* as taught in testing courses is a diagram; *the V-Modell XT* is a process standard.

## Verification and validation

Boehm's often-quoted pair of questions separates them: are we building the product right, and are we building the right
product? **Verification** compares a work product with what it was made from. **Validation** compares it with the needs
of its users in their environment. A program can pass every verification and fail validation: the specification was
faithfully implemented and was wrong.

## The pairs, with the running example

```mermaid
flowchart LR
  un[User need] --> sr[System requirement]
  sr --> ar[Architecture]
  ar --> md[Module design]
  md --> code[Code]
  code --> ut[Unit test]
  ut --> it[Integration test]
  it --> st[System test]
  st --> at[Acceptance test]
```

The diagram follows the V from left to right as one path: four levels of description, the code, then four levels of
test in reverse order.

| Level | Specification for `MEDIAN` | Test basis and example test |
|---|---|---|
| User need | The middle mark, not spoiled by one very low one | Acceptance: the teacher's own class list |
| System | R1 to R8 | System: type the formula in the spreadsheet on DOS, save, load |
| Architecture | The engine computes; every user interface calls it | Integration: the same sheet in two front ends gives the same value |
| Module | `median_of` sorts and picks | Unit: 1, 2, 63, 64 and 65 values |

The **test basis** is the term for the document or knowledge from which tests are derived. Each pair gives three
benefits: the tests are designed early; designing them reviews the specification; and a failure points to the level
where the mistake probably lives.

## The W refinement

Critics of the plain V note that it seems to start testing only after coding. The **W-model** (Andreas Spillner, among
others) draws a second V alongside the first: every development activity has a simultaneous test activity, including
reviews of requirements and design, and planning of tests. Whether you draw one letter or two, the rule is the same:
test work starts when the thing to be tested is described, not when it runs.

## Using the V with short iterations

The V describes **dependencies**, not a calendar. One iteration may run a whole small V for one story: examples with the
user, a sketch of design, tests and code, then the tests from the bottom up. What changes is the size of the V, and the
need to run the higher levels again and again (regression), which makes automation important.

In regulated fields the V is often the frame for evidence. **IEC 62304** (medical device software), **ISO 26262** (road
vehicles) and **EN 50128** (railway software) ask, each in its own terms, for requirements, design and verification
activities with traceability between them, scaled by the severity of possible harm. They do not require you to work in
one large sequential pass.

## Costs, pitfalls, trade-offs

- **Cost**: maintaining four levels of specification is real work. For a small program, one page of requirements and a
  design note may stand for the top three levels. Merge levels that would only repeat each other.
- **Paper V**: documents written after the code, to satisfy a checklist, deliver none of the benefits.
- **One-way V**: a test that reveals a wrong requirement must change the left side. Plan for those arrows.
- **Gaps between levels**: a system requirement with no module to carry it, or a module nobody asked for. A traceability
  table (chapter 10) shows both.
- **Non-functional needs** (speed, memory) often have no natural home. Write them at system level with a number, and
  decide at which level each can first be measured.

## Exercise for advanced readers

Draw the V for a floppy-writing tool that talks to real hardware. Which level can only be executed with the hardware
present? What would you do to move as many checks as possible below that level?

## Further reading

- The V-Modell XT documentation published by the German federal government.
- Andreas Spillner and Tilo Linz, *Software Testing Foundations*.
- INCOSE, *Systems Engineering Handbook*.

[Previous in depth](02-life-cycles.md) | [Back to the chapter](../03-v-model.md) | [Course index](../README.md) | [Next in depth](04-agile.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
