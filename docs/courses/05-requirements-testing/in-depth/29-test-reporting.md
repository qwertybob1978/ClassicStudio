# 29. Test planning, reporting and when to stop: in depth

[Back to the chapter](../29-test-reporting.md) | [Course index](../README.md)

Welcome. People do not want to read every test result; they want help to decide. Here you will learn what to put in a
plan and a report, which numbers can mislead, and how to know when to stop.

## Test strategy, plan, report

A **strategy** or approach says how an organisation or product tests in general; a **plan** says what will happen for
this release; a **report** says what did. ISO/IEC/IEEE 29119-3 gives templates, which replaced those of IEEE 829. Use
them as a memory aid.

James Bach's heuristic test strategy model and the one-page "test charter" styles show that a plan can be small. What a
plan must force is a choice: what will **not** be tested.

## Risk-based allocation

| Risk | Likelihood | Impact | Test response |
|---|---|---|---|
| wrong median for even counts | low | high | unit and acceptance examples |
| stack overflow on 8088 | medium | high | nested formulas on the smallest target |
| slow on 64 values | low | low | one timing |

State the **residual risk** after testing: that is what the decision maker accepts.

## Entry, exit and suspension

Why decide this in advance? Under pressure it is very tempting to move the finishing line.

Entry criteria: build installs, smoke test passes. **Suspension** criteria: stop and return the build when testing it
further is waste. Exit criteria combine coverage (requirements, risks), results (no open faults above a level) and
judgement. "All planned tests run" says nothing if the plan was weak.

## Measures and what they hide

A number feels solid. Before you quote one, ask what it leaves out.

| Measure | Hides |
|---|---|
| 98 per cent passed | what the failing 2 per cent are |
| number of test cases | their quality and overlap |
| code coverage | missing code and weak checks |
| faults found per week falling | perhaps testing slowed, or the easy faults are gone |
| faults per developer | difficulty of the work; invites hiding |

Goodhart's law, in its common wording, warns that a measure used as a target stops being a good measure. Pair each number
with a sentence that interprets it.

**Reliability growth models** fit a curve to the rate of found faults to predict those remaining (for instance the
Goel-Okumoto model, 1979). Their assumptions, such as testing that resembles use, rarely hold exactly.

**Fault seeding** plants known faults and estimates from the share found how many real ones remain. It assumes the planted
faults resemble real ones. Do not ship them.

## Zero failures is not zero risk

Suppose n independent runs, drawn like real use, all pass. A rough rule (the *rule of three*) says that the failure
probability per run is, with about 95 per cent confidence, below 3 / n. To claim fewer than one failure in 10 000 runs
needs about 30 000 failure-free runs. Hand-chosen test cases are not random samples of use, so the rule does not apply to
them directly.

## A report on one page

```text
Test report: spreadsheet with MEDIAN, version v1.1
Tested:      R1 to R8, host (gcc) and DOS (Open Watcom, DOSBox)
Results:     record counts of passed, failed, not run
Open faults: list with severity
Not tested:  real 8088 hardware; other ports of the engine
Risk:        stack use with nested MEDIAN measured or not
Advice:      release, release with limits, or wait, with the reason
```

This is an empty form with examples, not the result of a run. Lead with the advice and the risks; put logs in annexes.
Readers who stop after five lines should still have the truth.

## When to stop

Stop when the information gained no longer justifies the cost, given the risk that remains, and say who decided. When
time runs out first, report it as exactly that.

## Further reading

- Rex Black, *Managing the Testing Process*.
- Michael Lyu (editor), *Handbook of Software Reliability Engineering*.
- ISO/IEC/IEEE 29119-3.

## Your next step

Write a five-line report for your last change, with one line for what you did not test. Honest reports are how people
come to trust you.

[Previous in depth](28-ci.md) | [Back to the chapter](../29-test-reporting.md) | [Course index](../README.md) | [Next in depth](30-release.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
