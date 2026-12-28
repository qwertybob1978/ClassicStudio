# 26. Test levels and regression: in depth

[Back to the chapter](../26-test-levels.md)

Welcome! Testing has its own language, and knowing it helps you plan and talk about your work. Here are the main words
and the reasons behind them.

## Vocabulary

In ISTQB usage the usual **levels** are component (unit), component integration, system, system integration and
acceptance testing. **Types** of testing (functional, non-functional, and those related to change) cut across the levels.
**Confirmation testing** checks that a fault is repaired; **regression testing** checks that nothing else broke.

## The pyramid

Mike Cohn's test pyramid puts many fast unit tests at the base and few slow end-to-end tests at the top. It is a
heuristic about cost and feedback, not a ratio to be met.

```mermaid
flowchart TD
    A[end to end: few] --> B[integration: some]
    B --> C[unit: many]
```

## What makes a test trustworthy

It is **fast**, **independent** of other tests, **repeatable**, checks itself and is written close in time to the code.
A test that sometimes fails without a change (a *flaky* test) teaches people to ignore failures; repair or remove it.
Timing, random numbers, the clock and shared files are the usual causes.

## Choosing what to run

When the whole suite is too slow for each change, run the fast tests on every change and the slow ones before merging or
at night, as long as someone looks at the nightly result.

## Your next step

Time your test run and note which tests are slowest. If you can make one of them a unit test, you will run it far more
happily.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
