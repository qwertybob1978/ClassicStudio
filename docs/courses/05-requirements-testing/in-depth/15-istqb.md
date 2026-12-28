# 15. ISTQB: the scheme, the words and the test process: in depth

[Back to the chapter](../15-istqb.md) | [Course index](../README.md)

Welcome. You may wonder what a testing certificate is and whether you want one. This page gives you the background to
decide. It is not an exam course, so when you prepare for an exam, let the official syllabus guide you.

## The organisation and the scheme

The International Software Testing Qualifications Board was founded in 2002. National boards and exam providers offer
its examinations. The scheme has a **Foundation** level as the entry, **Advanced** level modules (for instance for test
management and test analysis) and **Specialist** and **Expert** material. Module names and structure change, so take
the current list from [istqb.org](https://www.istqb.org).

The Foundation Level syllabus version **4.0** was released in April 2023, with an errata version **4.0.1** in 2024.
Earlier versions (2011, 2018) are still found in books. Version 4.0 gave more room to Agile practices such as
test-first approaches and whole-team quality. Check for a newer version before you study.

## The structure of syllabus 4.0

It has six chapters, whose subjects are: fundamentals of testing; testing throughout the software development life
cycle; static testing; test analysis and design; managing the test activities; test tools. Learning objectives carry
**cognitive levels**, from K1 (remember) through K2 (understand) to K3 (apply), and higher levels in advanced modules.

## The test process

Why name the activities? So that none is skipped by accident, especially the ones before and after running tests.

```mermaid
flowchart LR
  plan[Planning] --> analysis[Analysis]
  analysis --> design[Design]
  design --> implement[Implementation]
  implement --> execute[Execution]
  execute --> complete[Completion]
  monitor[Monitoring and control] --> plan
  monitor --> execute
```

The diagram shows the activities in their usual order, with monitoring and control running alongside and steering the
others. In practice they overlap and repeat.

## One thread through the process, for R5

| Activity | Work product |
|---|---|
| Planning | "limits are a risk; test on host and on the smallest DOS target" |
| Analysis | test condition: the limit on the count of numbers |
| Design | cases: 64 numbers give a value; 65 give `#NUM!` |
| Implementation | the loop that fills column B, the checks, the build command |
| Execution | a run on a given version, with results |
| Completion | report; keep the tests as regression tests |

## Words worth getting right

Shared words save arguments. You do not need to learn them by heart; use them and they will stay.

| Term | Meaning, in short |
|---|---|
| test basis | what the tests are derived from |
| test condition | something that can be tested |
| test case | preconditions, inputs, expected results, postconditions |
| test procedure | cases in the order they are run |
| testware | everything produced by testing |
| confirmation testing | checking that a repaired fault is gone |
| regression testing | checking that a change broke nothing else |

The ISTQB glossary, available on line, gives the official wording.

## The relation to ISO/IEC/IEEE 29119

The 29119 family covers general concepts (part 1), test processes (part 2), test documentation (part 3), test
techniques (part 4) and keyword-driven testing (part 5). The older documentation standard IEEE 829 was superseded by
part 3. The series drew open criticism, notably from the context-driven testing community, which in 2014 petitioned
against it, arguing that there was no real consensus behind it and that it favoured documents over thinking. It is
useful as a catalogue; tailor it.

## Other schools of thought

The **context-driven** school (Cem Kaner, James Bach, Brett Pettichord and others) holds that there are good practices
in context, but no best practices. Bach and Michael Bolton distinguish **testing** (learning by exploring and
experimenting) from **checking** (machine-decidable comparison). Agile practitioners stress testing as a team activity.
A certificate shows knowledge of a common vocabulary and basic techniques; it does not show skill at finding faults,
which comes from practice with real products.

## Further reading

- The current CTFL syllabus and glossary at [istqb.org](https://www.istqb.org).
- Dorothy Graham, Rex Black and Erik van Veenendaal, *Foundations of Software Testing*.
- Cem Kaner and others, *Lessons Learned in Software Testing*.

## Your next step

Follow one requirement of your own through the six activities, as the table does for R5. A few lines for each is
enough, and you will have used the process for real.

[Previous in depth](14-testing-principles.md) | [Back to the chapter](../15-istqb.md) | [Course index](../README.md) | [Next in depth](16-levels-types.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
