# 21. Test-driven development: in depth

[Back to the chapter](../21-tdd.md) | [Course index](../README.md)

Welcome. Test-first work can feel backwards on the first day. Stay with it for a little while: the small steps are
there to keep you from being lost. This page shows the finer points and also the limits.

## Origins

Knowing that the idea is old and practical may help you treat it as a tool rather than a belief.

Test-first programming is old: early space projects prepared expected results before runs. Kent Beck made it a named
discipline within Extreme Programming and set it out in *Test-Driven Development: By Example* (2002); he has described
it as a rediscovery.

## The cycle, more precisely

1. Keep a short **list** of behaviours still to do.
2. Write **one** test and watch it fail for the expected reason.
3. Make it pass in the simplest way, even a crude one.
4. Remove duplication and improve names, running the tests often.

```mermaid
stateDiagram-v2
  [*] --> Red
  Red --> Green : simplest code passes
  Green --> Refactor : tidy
  Refactor --> Green : tests still pass
  Green --> Red : next test
  Green --> [*] : list empty
```

The diagram shows the three states of the work and the moves between them.

Beck names ways to reach green: *fake it* (return a constant), *obvious implementation*, and *triangulation* (add a
second example that forces generality). Robert C. Martin states stricter "three laws" with cycles of seconds; many
practitioners use larger steps and shrink them when surprised.

A compile error in C is a poor "red". Declare the function and return a wrong value first, so that the test fails for
the reason you intended. The chapter's version fails with `#NAME?` for every check, including, correctly, the error
cases, which expect other codes.

## Two schools

The **classic** (Detroit or Chicago) style works from the inside, with real collaborators, and checks state. The
**London** style (Freeman and Pryce, *Growing Object-Oriented Software, Guided by Tests*) works from the outside in,
uses mock objects to design the roles between parts, and checks interactions. An acceptance test forms an outer loop
around many inner loops.

## Refactoring

Martin Fowler defines refactoring as changing structure without changing observable behaviour. It is the step most often
skipped, and skipping it produces tested but tangled code. After the chapter's changes, candidates are:

- `median_of` mixes sorting and selecting; two functions read better.
- `acc.keep = 0` at one call and a buffer at another: an initialiser function would make forgetting impossible.
- `acc_add` calls `fail` for the 65th value but still counts it; is the count meaningful afterwards? The caller checks
  `eerr` first, so it is never used. A comment or a test documents that.

The median of two large values is computed by adding them and halving. With the fixed-point build the sum could
overflow before the division: a test to add on the smallest target.

## Evidence

Studies are mixed. Nagappan and colleagues (2008) reported that four industrial teams at Microsoft and IBM using TDD
had pre-release defect densities 40 to 90 per cent lower than comparable teams, while the teams judged that initial
development took roughly 15 to 35 per cent longer. These were case studies, not controlled experiments. Fucci and
colleagues (2017) concluded that the benefit seems to come from small, steady steps more than from writing the test
first.

## Limits

- Exploratory work, where you do not know what you want: spike first, then start again test first.
- Looks, feel and timing: check by eye and with measurements.
- Algorithms with hard cases (concurrency, numeric stability): examples alone will not find them.
- Tests tied to implementation make refactoring painful: test behaviour.

The chapter's tests agree with the chapter's code by construction. A teacher's examples, or a second implementation as
an oracle, are independent checks.

## Further reading

- Kent Beck, *Test-Driven Development: By Example*.
- Steve Freeman and Nat Pryce, *Growing Object-Oriented Software, Guided by Tests*.
- Martin Fowler, *Refactoring*.

## Your next step

Choose a tiny behaviour, write the test, watch it fail, make it pass, tidy up. Go round three times before you judge
the method. Small steps are not a sign of being slow.

[Previous in depth](20-unit-testing.md) | [Back to the chapter](../21-tdd.md) | [Course index](../README.md) | [Next in depth](22-test-doubles.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
