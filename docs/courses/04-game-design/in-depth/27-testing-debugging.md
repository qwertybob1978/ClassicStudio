# In depth: testing and debugging

[Back to chapter 27](../27-testing-debugging.md) | [Course index](../README.md)

Welcome. Every programmer writes faults, so finding them calmly is a skill worth having. This page shows why a
repeatable game is easy to test and gives you a method for debugging. You can finish the course without it.

## Fault, error, failure

Three words help you talk clearly about what went wrong. Testing standards distinguish a **mistake** by a person, the
**defect** (fault) it leaves in the code or design, and the **failure** that is seen when the defect runs. One defect
can cause many failures, or none for years.

## Why games are testable when they are deterministic

Given the same start, the same seed and the same input on the same frames, a deterministic game does the same thing. Then:

- a fault can be replayed;
- a test can assert on state (lives, dots left, the ending reached);
- two implementations can be compared frame by frame.

The repository uses all three. Engines expose `test_endings`, `test_ending()` and `test_dump()` when built with
`RETRO_TEST_HOOKS`; `.cmtest` scripts give keys and waits and assert on state, ending or screen text; and the C++ editions
are compared with the C originals on a PC backend (the **golden** step of `platforms/cpp/build.py`), with every picture and
sound call required to match.

```mermaid
flowchart LR
    S["Script: keys and frames"] --> E["Engine on the PC"]
    E --> D["State dump"]
    D --> C{"As asserted?"}
    C -->|yes| P["Pass"]
    C -->|no| F["Fail, with the step"]
```

In a scripted test your input goes in, the state comes out, and a comparison tells you at which step things went
differently.

A **golden test** compares with a stored or reference result. It notices every change, intended or not, so keep the
differences small and reviewable.

## Levels of testing a game

No single level catches everything, which is why you use several.

| Level | Here | Catches |
|---|---|---|
| exporters and documents | unit and golden-text tests | wrong headers |
| engine rules | host tests | rule faults |
| whole game, scripted | Tests pane | broken endings |
| on the target or emulator | manual and smoke runs | memory, speed, drivers, screen |
| people | playtests | design faults |

Do run your game on the target, because a program that passes on a PC can still fail there: `int` is 16 bits on DOS
small models and the 6502, `char` may be signed or unsigned, memory is scarce and stacks are small. A score kept in
`int` overflows at 32767 on those machines.

## Debugging as an experiment

It is tempting to change things and hope. This order is calmer and usually faster:

1. **Reproduce**; write the steps.
2. **Shrink** them until nothing can be removed.
3. **Form a hypothesis** that predicts something you have not looked at.
4. **Test** it with one observation or change.
5. **Fix**, then keep the reproduction as a test.
6. Ask where else the same mistake lives.

For faults that appeared recently, **bisection** of the history finds the change that caused them in a logarithmic number
of steps (`git bisect`).

## Faults that happen rarely

Record the seed, the frame number and the input. A ring buffer of the last few hundred key events costs little and turns a
"once in twenty games" report into a replay. Usual suspects: an uninitialized variable, an index one past the end, an
interrupt changing a value while it is read, and overflow of a counter after long play.

## Edges to try

Faults like to hide at the edges, so try these on purpose.

- zero, one and the maximum of every counter and table;
- two events in the same step;
- input while paused, during a transition, and at the ending;
- a level without any of the thing the code assumes.

## Your next step

Think of the last fault you met and write the steps to reproduce it. If you can turn them into a test, do so; that fault
will not surprise you again. Chapter 28 looks at speed.

## Further reading

- David J. Agans, *Debugging: The 9 Indispensable Rules*.
- Andreas Zeller, *Why Programs Fail*.
- Glenford J. Myers, *The Art of Software Testing*.
- [Course 5](../../05-requirements-testing/README.md) of this repository.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
