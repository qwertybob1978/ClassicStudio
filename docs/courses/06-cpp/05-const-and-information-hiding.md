# 5. What a class shows: `const` and information hiding

## Goal

At the end you can decide which functions a class offers, mark the ones that only read, and test the edges of what the
class accepts.

## Words you need

- **Getter**: a function that gives a value back, such as `percent()`.
- **Setter**: a function that changes a value, such as `set_percent()`.
- **Refactoring**: changing the inside of code without changing what it does.
- **Boundary**: the edge of a range, such as 0 and 100 for a percentage.

## Do not give everything a getter and a setter

It is tempting to write a getter and a setter for every member. But then the class protects nothing: it is a `struct`
with more typing. Ask instead: **what does the caller need?**

Here is a volume control:

<!-- quote: docs/courses/06-cpp/solutions/ch05.cpp -->
```cpp
    int percent() const
    {
        return step_ * (100 / STEPS);
    }
    // Refuses a value outside 0..100 and keeps the old one.
    bool set_percent(int percent)
    {
        if (percent < 0 || percent > 100) return false;
        step_ = (percent + 5) / (100 / STEPS);
        return true;
    }
```

Inside, the volume is a **step** from 0 to 10. Outside, the caller only sees percent. `set_percent` refuses a value that
makes no sense and answers `false`, so the caller knows. The `+ 5` rounds to the nearest step instead of always down.

## Information hiding

The number of steps is a **decision** of the class. No caller knows it. So you can change it to 20 steps tomorrow, and
not one other line of the program changes. Hiding decisions that may change is called **information hiding**. It is the
reason why large programs can still be changed.

## `const` correctness

Every function that changes nothing is marked `const`. A function that receives a `const Volume &` can then call those
functions, and only those.

Do this **from the start**. If you add `const` later, one change leads to the next: a function that calls your function
must then also be `const`, and so on through the whole program. It is much easier to be right from the first day.

## Refactoring

Refactoring means: make the code better without changing what it does. You can only do this safely when you have tests,
because the tests tell you whether it still does the same. Change a little, run the tests, change a little more. Without
tests, people stop improving old code because they are afraid to break it.

## Testing the boundaries

Most mistakes hide at the edges: `<` where `<=` was meant, or one step too many. So do not test only 50. For a range
from 0 to 100, test **-1, 0, 100 and 101**. For rounding, test on both sides of the middle: 44 goes down, 45 goes up.

## Follow along

1. Run `python build.py 5`. You see `11 checks, 0 failed`.
2. In `set_percent`, change `percent < 0` to `percent <= 0`. Run again. Which check finds the mistake? Put it back.
3. Refactor: keep a member `percent_` rounded to tens, in place of `step_`. The tests must pass without any change to
   them.

## Exercises

1. **Louder and quieter.** Add `void louder()` and `void quieter()`, one step each.
   *Check:* at 100 percent, `louder` changes nothing; at 0 percent, `quieter` changes nothing.
2. **Take `const` away** from `percent()` and build. Explain the message in your own words.

[Solutions](solutions/05-const-and-information-hiding.md)

## Common mistakes

- A getter that returns a pointer to a member. The caller can then change it. Return a `const` pointer or a copy.
- A setter that accepts anything. Then the class cannot keep its invariant (chapter 4).

**In depth:** [background and reference for advanced readers](in-depth/05-const-and-information-hiding.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
