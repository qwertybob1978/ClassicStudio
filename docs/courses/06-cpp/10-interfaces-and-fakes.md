# 10. Interfaces and fakes

## Goal

At the end you can cut a program in two at an **interface**, and test one part with a pretend version of the other.

## Words you need

- **Interface**: a class that only says what can be done, not how. All its functions are pure virtual.
- **Abstract class**: a class you cannot make an object of, because it has a pure virtual function.
- **Fake**: a simple stand-in that works. **Stub**: a stand-in that only gives fixed answers.

## The problem with time

A game lets you fire once every 500 milliseconds. How do you test that? If the test really waits, it is slow. If the
code reads the computer's clock itself, the test cannot choose the time.

## The solution: ask an interface

<!-- quote: docs/courses/06-cpp/solutions/ch10.cpp -->
```cpp
class Clock
{
  public:
    virtual ~Clock()
    {
    }
    virtual unsigned long now() = 0; // milliseconds
};
```

`Cooldown` receives a `Clock &` in its constructor. It does not know which clock. The game gives it a real timer; the
test gives it a `FakeClock`, whose time the test sets:

```mermaid
classDiagram
    class Clock {
        +now() unsigned long
    }
    class Cooldown {
        +try_fire() bool
    }
    class FakeClock {
        +unsigned long time
        +now() unsigned long
    }
    Clock <|-- FakeClock : implements
    Cooldown --> Clock : uses
```

The arrow from `Cooldown` to `Clock` says that the rule depends on the interface only.

PanelsPP is built in this way. Windows talk to `pp::Backend` (`platforms/panelspp/include/pp/backend.hpp`). On MS-DOS the
backend draws on the screen. In tests on your PC, `pp::FakeBackend` only remembers what was asked.

## Why this design?

The part with the **rules** should not know the part with the **hardware**. Then the rules can be tested in a second on
any machine, and you can move the program to another computer by writing a new backend only. This is called
**depending on interfaces**.

The object does not make its own clock; someone gives it one. Our rule: **a dependency comes in through the
constructor**.

## A detail: time that wraps around

A millisecond counter in an `unsigned long` reaches its largest value after some weeks and starts again at 0. The test
`the_clock_may_wrap_around` checks this. `now - last_` with unsigned numbers still gives the right difference, but
`now < last_ + wait_` does not.

## Small releases

Keep your program in a state that runs, every day, and show it to the people who will use it often. This is called
working in **small releases**. Interfaces help: you can show a window while the part behind it is still a fake.

## Follow along

1. Run `python build.py 10`. You see `6 checks, 0 failed`.
2. Change `now - last_ < wait_` into `now < last_ + wait_` and run again. Read what fails. Put it back.

## Exercises

1. **Remaining.** Add `unsigned long remaining()`. *Check:* 500 just after firing, 0 after the wait.
2. **Dice.** Make a `Dice` interface and a fake that returns a list of numbers. *Check:* test a game rule with it.

[Solutions](solutions/10-interfaces-and-fakes.md)

## Common mistakes

- An interface for everything. Add one where a test or a second version needs it.
- Forgetting the virtual destructor of an interface.

**In depth:** [background and reference for advanced readers](in-depth/10-interfaces-and-fakes.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
