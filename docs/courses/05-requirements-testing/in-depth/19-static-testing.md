# 19. Static testing: reviews, warnings and analysis: in depth

[Back to the chapter](../19-static-testing.md) | [Course index](../README.md)

Welcome. Reading carefully is one of the cheapest ways to find faults, and it works before any program exists. This
page shows you how to read with a purpose, and how to let tools do the dull part.

## Review types

Not every document needs a formal meeting. Match the effort to the risk.

| Type | Led by | Purpose | Formality |
|---|---|---|---|
| Informal review | anyone | quick feedback | none |
| Walkthrough | the author | explain, gather questions, share knowledge | low |
| Technical review | a moderator or lead | decide on technical quality | medium |
| Inspection | a trained moderator | find as many faults as possible, collect data | high |

**ISO/IEC 20246** describes a generic review process for work products: planning, initiation, individual review,
communication and analysis of findings, fixing and reporting.

## Fagan inspection

Why so formal? The roles and the preparation stop a meeting from becoming a chat about style.

Michael Fagan described formal inspections at IBM in "Design and Code Inspections to Reduce Errors in Program
Development" (*IBM Systems Journal*, 1976). The essential elements: entry criteria, defined roles (moderator, author,
reader, inspectors), individual preparation, a meeting in which the material is read aloud or paraphrased, logging
faults **without** designing repairs, rework, and follow-up, with data used to improve the process.

```mermaid
flowchart LR
  planning[Planning] --> overview[Overview]
  overview --> preparation[Preparation]
  preparation --> meeting[Meeting]
  meeting --> rework[Rework]
  rework --> follow[Follow-up]
```

The diagram shows the six steps of the inspection in order.

Fagan reported substantial gains in quality and productivity. Later studies, for instance Lawrence Votta's "Does every
inspection need a meeting?" (1993) and experiments by Porter, Votta and colleagues, suggested that much of the finding
happens in individual preparation and that the meeting adds less than assumed, which supports today's asynchronous
reviews.

## Reading techniques

"Please review this" gets a skim. Give a lens:

- **Checklist-based**: questions drawn from past faults; refresh it, or it goes stale.
- **Perspective-based** (Basili and others): one reads as the user, one as the tester, one as the maintainer.
- **Scenario-based**: walk a concrete case through the text.

For R1 to R8 the tester's lens is strong: write one test per requirement; where you cannot, you have a finding.

## Static analysis

| Tool level | Finds, for example | |---|---| | Compiler warnings | unused variable, assignment in a condition, sign
mismatch | | Analyser (`gcc -fanalyzer`, Clang static analyser, Cppcheck) | some null dereferences, leaks, double frees
along paths | | Rule checkers (MISRA C, CERT) | forbidden constructs | | Sound analysers and proof tools (Frama-C,
Astrée) | prove absence of certain run-time errors, at a price in effort |

`gcc -fanalyzer` appeared in GCC 10 and is aimed at C. **Dynamic** tools such as AddressSanitizer and Valgrind are not
static testing: they need the program to run.

In general no analyser can be both complete and exact for interesting properties (a consequence of Rice's theorem). So
tools report **false positives** (warnings that are not faults) or miss faults, or both. A thousand ignored warnings
hide the important one: start clean, treat new warnings as errors, and justify each suppression in a comment.

## Making tools part of the work

- **Choose** the checks as a team and keep them in the repository.
- **Start with a baseline** on existing code: record the findings of today and fail only on new ones.
- **Triage** each finding: fault (repair), false positive (suppress with a reason) or not worth it (change the choice of
  checks).
- **Automate** it, and make the script fail: `cppcheck --error-exitcode=1` returns 1 when it reports something; without the
  option it returns 0.
- **Measure** with care: the number of findings shows where to look, not how good a programmer is.

## The compiler on old targets

Different compilers see different things. Building the same C with gcc, Open Watcom and cc65 is a free second opinion on
integer widths, `char` signedness and constructs outside the standard.

## Costs and pitfalls

Review costs the time of several people; aim it at what is risky and new. Commonly advised limits are small chunks (a
few hundred lines) and sessions of about an hour. Counting findings per reviewer, or per author, poisons honesty.

## Further reading

- Karl Wiegers, *Peer Reviews in Software*.
- Tom Gilb and Dorothy Graham, *Software Inspection*.
- The GCC manual on warning options and static analysis.

## Your next step

Ask someone to read one page of yours for ten minutes with one question in mind. Thank them for every finding: that is
how people keep helping you.

[Previous in depth](18-white-box.md) | [Back to the chapter](../19-static-testing.md) | [Course index](../README.md) | [Next in depth](20-unit-testing.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
