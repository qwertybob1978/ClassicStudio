# 5. Getters, setters and `const` correctness

## Goal

At the end you can decide what a class shows, and test the edges of what it accepts.

## Explanation

A getter for every member and a setter for every member is a `struct` with more typing. Ask what the caller needs.
`Volume` keeps a step from 0 to 10 but speaks in percent:

```cpp
int percent() const;
bool set_percent(int percent);   // false: refused, the old value stays
```

**Design lesson: information hiding.** The class hides a decision (eleven steps). You can change it to 16 steps without
touching any caller.

**`const` correctness** means: every function that changes nothing says `const`, from the start. Adding it later moves
through the whole program.

**Coding standard rule.** A getter is `const` and has the property's name; a setter is `set_` and only exists when it
can keep the object valid.

**Practice: refactoring.** Changing the inside of code without changing what it does, with the tests as a safety net.

**Testing: boundary values.** Faults live at edges. For a range 0..100 test -1, 0, 100 and 101. For rounding, test the
values on both sides of the middle: 44 and 45.

## Follow along

1. Run `python build.py 5`.
2. Change `percent < 0` to `percent <= 0`. Which check finds it?
3. Refactor: keep `percent_` rounded to tens instead of `step_`. The tests must pass without a change.

## Exercises

1. Add `void louder()` and `void quieter()`. *Check:* boundary tests at both ends.
2. Remove `const` from `percent()` and build. Explain the message.

## What can go wrong

- A getter that returns a pointer to a member lets the caller change it. Return a `const` pointer or a copy.
