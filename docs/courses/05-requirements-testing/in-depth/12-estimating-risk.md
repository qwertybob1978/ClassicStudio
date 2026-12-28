# 12. Estimating, planning and risk: in depth

[Back to the chapter](../12-estimating-risk.md) | [Course index](../README.md)

Welcome. Nobody knows the future, and you are not expected to. A good estimate says honestly how unsure you are. Here
you will learn why we tend to guess too low, and what helps.

## Why estimates go wrong

These are habits of the human mind, not personal failings. Knowing them lets you correct for them.

- **Planning fallacy** (Daniel Kahneman and Amos Tversky): we imagine the smooth path, although our own past shows
  otherwise. The remedy is the *outside view*: how long did similar things actually take?
- **Anchoring**: the first number heard pulls all later ones.
- **Forgotten work**: review, tests, manual, release, and the interruptions of the week.
- **Pressure**: an estimate negotiated downwards is a wish.

The **cone of uncertainty**, popularised by Steve McConnell from earlier work of Boehm, pictures the range of estimates
narrowing as the project learns. It does not narrow by itself; only decisions and working software narrow it.

## Methods

Why so many methods? Each protects you against a different mistake, so pick the one that fits yours.

| Method | How | Note |
|---|---|---|
| Analogy | compare with finished work | needs a record |
| Decomposition | split and add up | finds forgotten work |
| Three-point | optimistic, likely, pessimistic | makes the range explicit |
| Wideband Delphi | experts estimate alone, discuss, repeat | reduces anchoring |
| Planning poker | Delphi with cards; described by James Grenning (2002), popularised by Cohn | for relative sizes |
| Parametric | formulas such as Boehm's COCOMO II | needs calibration |
| Counting flow | use past throughput | no estimate per item |

## Three-point estimation worked

The formulas from the PERT technique of the late 1950s, with `a` optimistic, `m` most likely, `b` pessimistic:

`expected = (a + 4m + b) / 6` and `standard deviation = (b - a) / 6`

| Task (hours) | a | m | b | expected | sd |
|---|---|---|---|---|---|
| requirements | 0.5 | 1 | 3 | 1.25 | 0.42 |
| code | 1 | 2 | 6 | 2.5 | 0.83 |
| tests | 1 | 2 | 4 | 2.17 | 0.50 |
| manual and release | 0.5 | 1 | 2 | 1.08 | 0.25 |
| total | | | | 7.0 | 1.09 |

Standard deviations do not add; their squares do (0.17 + 0.69 + 0.25 + 0.06 gives about 1.18, whose root is about
1.09). This assumes the tasks vary **independently**, which they often do not: a
misunderstood requirement makes them all late together. Treat the range as optimistic. Note also that the sum of the
likely values (6 hours) is below the expected total (7 hours), because delays are larger than gains.

## Monte Carlo from history

If you know how many items you finished in each of the last ten weeks, draw weeks at random and add until the backlog is
done; repeat thousands of times. The result is "85 per cent of runs finish within 7 weeks". It rests on the future
resembling the past.

## Risk

ISO 31000 defines risk broadly as the effect of uncertainty on objectives. For planning, a list is enough:

| Field | Example |
|---|---|
| Cause | 64 doubles are kept on the stack |
| Event | the stack overflows on a small target |
| Effect | crash, lost work |
| Likelihood, impact | 1 to 5 each |
| Response | measure stack use; test nested calls |
| Trigger and owner | before release; the developer |

Responses are usually grouped as **avoid**, **reduce**, **transfer** and **accept**.

`exposure = likelihood x impact` sorts a list, but the numbers are ranks, not quantities: multiplying them is a
convenience. A rare catastrophe and a frequent nuisance can have the same score and need different treatment. Look at
every risk with a high impact whatever its score.

**Product risks** (the software does harm or fails) steer testing: more effort where the risk is larger. This is
**risk-based testing**. **Project risks** (a person is ill, a compiler is unavailable) steer the plan.

A **pre-mortem** (Gary Klein) finds risks that politeness hides: imagine that the release has failed, and let everyone
write why.

## Honest communication

Say the range, what it assumes, and when you will know more. "Two to four days if the engine can reuse the running
totals; I will know on Tuesday" is more useful than "three days".

## Further reading

- Steve McConnell, *Software Estimation: Demystifying the Black Art*.
- Mike Cohn, *Agile Estimating and Planning*.
- Tom DeMarco and Timothy Lister, *Waltzing with Bears*.

## Your next step

Write down your estimate before your next task and the real time after it. Do that five times. You will then know
something about your own work that no book can tell you.

[Previous in depth](11-design-documents.md) | [Back to the chapter](../12-estimating-risk.md) | [Course index](../README.md) | [Next in depth](13-version-control.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
