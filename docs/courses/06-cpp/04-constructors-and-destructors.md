# 4. Constructors and destructors

## Goal

At the end you can make sure that an object is correct from the moment it exists, and you know when it ends.

## Explanation

A **constructor** runs when an object is made. A **destructor** (`~Name`) runs when it ends: at the closing brace for
an object on the stack, at `delete` for one on the heap.

```cpp
TimeOfDay(int hours, int minutes) : hours_(0), minutes_(0)   // the initialiser list
{
    add_minutes(hours * 60L + minutes);
}
```

Set every member in the initialiser list, in the order the class declares them.

**Design lesson: invariants.** An **invariant** is something that is true of an object all its life:
`0 <= minutes_ < 60`. The constructor makes it true, and every member function keeps it true. Code that uses the object
never has to check.

**Memory: lifetime.** Objects in a block end in the opposite order of their making. Note `60L`: on a 16-bit machine
an `int` goes to 32767, and 24 hours are 1440 minutes, but 24 hours of seconds do not fit.

**Coding standard rule.** A constructor with one argument is `explicit`, so that a number never turns into an object by
accident. No global objects with constructors: on small machines you cannot be sure they run.

**Practice and testing: test first, the TDD cycle.** Write a failing test (red), write the least code that passes it
(green), then tidy (refactor). Then the next test.

## Follow along

1. Run `python build.py 4` and read [`solutions/ch04.cpp`](solutions/ch04.cpp).
2. Do the cycle yourself: write `TimeOfDay t(23, 59); t.add_minutes(2);` with its checks first, see them fail against
   an empty `add_minutes`, then write it.

## Exercises

1. Add `bool earlier_than(const TimeOfDay &other) const`. *Check:* test equal times too.
2. Add a `printf` to `~LogSection` and predict the order of two nested blocks before you run it.
3. What is wrong with `TimeOfDay now();`? *Check:* try to call `now.hours()` and read the message.

## What can go wrong

- `TimeOfDay now();` declares a function, not an object.
- A member missing from the initialiser list holds rubbish until you assign it.
