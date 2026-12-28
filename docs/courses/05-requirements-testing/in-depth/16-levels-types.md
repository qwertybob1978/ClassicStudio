# 16. Test levels and test types: in depth

[Back to the chapter](../16-levels-types.md) | [Course index](../README.md)

Welcome. "Unit test" and "integration test" sound precise until two people use them differently. This page helps you
see what really matters: how big the thing under test is, what you ask about it, and how fast you get an answer.

## Levels in more detail

Why separate levels? Each one finds a different kind of mistake, and finds it at a different price.

| Level | Object | Test basis | Typical finder |
|---|---|---|---|
| Component (unit) | function, module, class | detailed design, code | developer |
| Component integration | interfaces between components | design | developer |
| System | the whole product | requirements | tester or team |
| System integration | the product with other systems | interface specifications | team |
| Acceptance | the product in use | user needs, contracts | users, customer |

Names vary. "Integration test" means a test with a real database to one team and a test of two classes to another.
Google's engineering practice therefore classifies tests by **size** (small, medium, large) according to the resources
they may use: one process, one machine, or several. Such a rule can be enforced by a tool; a definition of "unit"
often cannot.

## Shapes of a portfolio

Mike Cohn's **test automation pyramid** (in *Succeeding with Agile*, 2009) has many fast unit tests at the base, fewer
service tests, and few tests through the user interface. The reason is economic: lower tests are faster, more stable and
point closer to the fault. Kent C. Dodds' "testing trophy" puts the weight on integration tests, for web applications
where most faults are in the wiring. An inverted pyramid, mostly end-to-end tests, is often called the *ice-cream cone*
and is slow and brittle.

For an emulator-based product the argument for the pyramid is strong: a host test runs in milliseconds, while booting an
emulated PC takes many seconds.

## Types

A type is simply the question you are asking, so you can ask it of something small or large.

- **Functional**: what it does.
- **Non-functional**: how well (chapter 25).
- **Structural** (white box): guided by the internals (chapter 18).
- **Change-related**: confirmation and regression.

Any type can occur at any level: performance of one function, usability of the whole product.

## Smoke and sanity tests

A **smoke test** is a shallow, broad check that a build is worth testing: does it start, can the main paths be reached?
The pipeline of this repository starts the IDE with a smoke option and starts each project template; its documentation
states honestly what "started" means there. *Sanity test* is used loosely for a narrow check after a small change.

## Regression: choosing what to run again

Running everything is simplest and safe while it is fast. When it is not:

| Strategy | Idea | Risk |
|---|---|---|
| Retest all | run everything | slow feedback |
| Selection by change | run tests that cover changed code | indirect effects missed |
| Prioritisation | run likely failures first | none, if all still run |
| Tiers | fast set on each commit, full set nightly | late news from the full set |

## Flaky tests

A **flaky** test passes and fails on the same code. Causes: timing, order dependence, shared files, randomness without
a fixed seed, external services. Flaky tests teach people to ignore red. Quarantine them visibly, with an owner and a
date, and repair or delete them; never only re-run until green.

Suppose a suite of 500 independent tests, each wrongly failing once in 1000 runs. The chance that a whole run is free of
false alarms is 0.999 to the power 500, about 61 per cent. Small unreliabilities add up.

## Sorting this repository's tests

A link test checks documents: a static check, run as a component test of the documentation. The emulator guest tests
are system-level: real programs, emulated machine. The course tests build the courses' programs and compare output:
functional tests of *the teaching material*. The difficulty of sorting them is normal. The labels serve planning:
where are we blind?

## Further reading

- Mike Cohn, *Succeeding with Agile*.
- Titus Winters and others, *Software Engineering at Google*, the chapters on testing.
- John Micco, "Flaky Tests at Google and How We Mitigate Them", Google Testing Blog (2016).

## Your next step

List the tests of one project by level and type. Look for the empty corner: that is where your next test will teach you
the most.

[Previous in depth](15-istqb.md) | [Back to the chapter](../16-levels-types.md) | [Course index](../README.md) | [Next in depth](17-black-box.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
