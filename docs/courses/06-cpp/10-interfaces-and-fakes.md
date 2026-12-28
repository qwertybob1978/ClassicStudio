# 10. Interfaces and abstract classes

## Goal

At the end you can cut a program at an interface and test one side with a fake of the other.

## Explanation

A class with only pure virtual functions and a virtual destructor is an **interface**. `Cooldown` needs the time, but
not a particular clock: it takes a `Clock&`. The game gives it a real timer; the test gives it a `FakeClock` whose time
the test sets.

PanelsPP is built this way: windows speak to `pp::Backend` (`platforms/panelspp/include/pp/backend.hpp`). On DOS the
backend draws; on your PC `pp::FakeBackend` only remembers.

**Design lesson: depend on interfaces.** The part with the rules should not know the part with the hardware.

**Memory: virtual destructors.** `delete` through a base pointer without a virtual destructor leaves the derived part
undone. Open Watcom needs care with templates here: see `platforms/panelspp/include/pp/signal.hpp`.

**Coding standard rule.** A dependency comes in through the constructor.

**Practice: small releases.** Keep the program runnable every day and show it often.

**Testing: fakes and stubs.** A **stub** answers with fixed values. A **fake** works, in a simple way. Both make time,
files and hardware obey the test.

## Follow along

Run `python build.py 10`. Read the second test: `now - last_` in unsigned arithmetic still gives the right difference
when the counter wraps. Change it to `now < last_ + wait_` and see it fail.

## Exercises

1. Add `unsigned long remaining()`. *Check:* 500 just after firing, 0 after the wait.
2. Make a `Dice` interface and a fake that returns a script of numbers; test a game rule with it.

## Solutions

[`solutions/ch10.cpp`](solutions/ch10.cpp).

## What can go wrong

- An interface for everything. Add one where a test or a second implementation needs it.
