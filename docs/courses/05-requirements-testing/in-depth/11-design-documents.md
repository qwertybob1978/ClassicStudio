# 11. Architecture and design documents: in depth

[Back to the chapter](../11-design-documents.md) | [Course index](../README.md)

Welcome. A design note is a way of thinking before it is a document. This page gives you a few lasting principles and
light notations, and shows you how to weigh alternatives for `MEDIAN`.

## Principles worth knowing

David Parnas, "On the Criteria to Be Used in Decomposing Systems into Modules" (1972), argued that each module should
**hide a design decision** that is likely to change, rather than represent a step of the processing. It remains the best
single test of a module boundary: what can I change inside without anyone noticing?

Two related measures: **cohesion** (do the things inside a module belong together?) and **coupling** (how much must
modules know about each other?). Aim for high cohesion and low coupling.

## Views instead of one picture

One drawing that shows everything usually explains nothing. Choose a view for the reader and the question.

No single diagram shows a system. Philippe Kruchten's "4+1" views (1995) separate logical structure, processes,
development organisation and physical deployment, tied together by scenarios. Simon Brown's **C4 model** zooms through
four levels: system context, containers, components, code. **ISO/IEC/IEEE 42010** standardises the idea that an
architecture description answers stakeholders' concerns through views. A template such as **arc42** gives a ready-made
table of contents. For a small project two pictures are often enough: the parts, and one important interaction.

```mermaid
classDiagram
  class UserInterface
  class SheetEngine {
    +ss_set()
    +ss_recalc()
    +ss_value()
  }
  class Storage {
    +ss_save()
    +ss_load()
  }
  UserInterface --> SheetEngine : calls
  SheetEngine --> Storage : same module in C
```

The diagram shows the parts as boxes: user interfaces call the engine; saving and loading belong to the engine's C module.
C has no classes; a box here means a module with its public functions.

## Architecture decision records

Michael Nygard proposed (2011) short, numbered records kept with the code: **title, status, context, decision,
consequences**. A record is not edited when the decision changes; a new one supersedes it.

Example:

| Part | Text |
|---|---|
| Title | 7. `MEDIAN` keeps values in a buffer on the stack |
| Status | accepted |
| Context | The engine has no heap on the smallest targets; `SUM` keeps only running totals. |
| Decision | A local array of 64 values; more gives `#NUM!`. |
| Consequences | Extra stack per active `MEDIAN`; a documented limit. |

The value lies in the *context*: a later reader can see whether it still holds.

## The alternatives for `MEDIAN`

| Approach | Extra memory | Time for n values | Notes |
|---|---|---|---|
| Collect, insertion sort | n values | about n squared / 4 comparisons on random data, n squared / 2 at worst | tiny code; fine for 64 |
| Collect, `qsort` | n values plus library | about n log n on average | pulls in code and an indirect call |
| Collect, quickselect (Hoare) | n values | about n on average, n squared at worst | more subtle code |
| No collection: for each value, count how many are smaller | none | about n squared, re-reading cells | no limit of 64; slow, more complex with ranges |

With n at most 64, the worst case of insertion sort is 2016 comparisons. Simplicity wins; write down that the choice
depends on the limit.

## The stack question

With the chapter 21 change the array is `ss_num values[SS_MEDIAN_MAX]`. With `ss_num` as an 8-byte `double` that is
512 bytes; with the 32-bit fixed-point build (`SS_FIXED`) it is 256 bytes. Note two further points:

- The array is declared inside the `MEDIAN` branch of `parse_function`, but a compiler may reserve its room on **every**
  entry to that function, so formulas without `MEDIAN` may pay too.
- `parse_function` can be re-entered: `=MEDIAN(MEDIAN(A1),2)` or deeply nested expressions multiply the cost.

The second point is a test to write; the first is something to check in the compiler's listing. Alternatives are a
`static` buffer (no stack, but nesting would overwrite it) or a separate function that owns the array.

## What belongs in a design note

Keep it short enough to be read. These are the parts that help a reviewer to disagree with you usefully.

Problem and goals; **non-goals**; the approach; alternatives and why not; effects on interfaces, data formats, memory and
the manual; risks and how you will find out; open questions. Leave out what the code already says.

Review it before coding. A design review of ten minutes that rejects an approach saves days.

## Keeping documents true

Keep them in the repository, change them in the same commit as the code, and check what can be checked (this repository
tests that documentation links resolve and that course excerpts still exist). Diagrams as text, such as Mermaid, can be
reviewed line by line; renderers differ, so keep the syntax plain.

## Further reading

- David Parnas, "On the Criteria to Be Used in Decomposing Systems into Modules".
- John Ousterhout, *A Philosophy of Software Design*.
- Paul Clements and others, *Documenting Software Architectures: Views and Beyond*.
- Michael Nygard, "Documenting Architecture Decisions".

## Your next step

Before your next change, write five lines: the problem, your choice, one alternative, why not, and one risk. Show them
to someone. It gets easier every time.

[Previous in depth](10-traceability.md) | [Back to the chapter](../11-design-documents.md) | [Course index](../README.md) | [Next in depth](12-estimating-risk.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
