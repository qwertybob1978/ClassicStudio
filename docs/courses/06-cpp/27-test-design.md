# 27. Test design: black box, white box, coverage

## Goal

At the end you can choose test cases from the description and from the code, and measure which lines ran.

## Words you need

- **Black box test**: chosen from what the function promises, without looking inside.
- **White box test**: chosen from the code, so that each path is used.
- **Coverage**: how much of the code ran while the tests ran.

## Two ways to choose

The function `days_in_month(year, month)` in [`solutions/ch27.cpp`](solutions/ch27.cpp) gives the number of days, or 0
for a month that does not exist.

**Black box.** From the promise you find groups of inputs that behave alike, and test one of each, plus the edges:
months 0 and 13 (just outside), 1 and 12 (just inside), a month with 30 days.

**White box.** From the code you see the rule for February, with three conditions:

<!-- quote: docs/courses/06-cpp/solutions/ch27.cpp -->
```cpp
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
```

The years 1999, 1996, 1900 and 2000 take every way through it.

```mermaid
flowchart TD
    A{year divides by 4} -->|no| N[28]
    A -->|yes| B{divides by 100}
    B -->|no| L[29]
    B -->|yes| C{divides by 400}
    C -->|yes| L
    C -->|no| N
```

Why use both? The white box cannot find a rule that was **forgotten**: there is no code for it to cover.

## Coverage

```
g++ -std=c++98 --coverage ch27.cpp -o ch27
./ch27
gcov ch27-ch27.gcno    (or gcov ch27.cpp, depending on your g++)
```

Open `ch27.cpp.gcov`. A line marked `#####` never ran. Read the number with care: it says what **ran**, not that the
result was checked. A test with no checks can reach 100 %. And a function that is very hard to cover usually does too
much.

## Follow along

1. Run `python build.py 27`. You see `9 checks, 0 failed`.
2. Put `//` before the line that calls `white_box();`, run again with coverage, and find the lines that did not run.

## Exercises

1. **Calculator.** Measure the coverage of your calculator tests (chapter 17). *Check:* every line of `apply` ran.
2. **Blind spot.** Find tests that run every line of `days_in_month` but would not notice if `year % 400` were removed.

[`solutions/ch27.cpp`](solutions/ch27.cpp) and [notes](solutions/27-test-design.md). See also
[course 5, chapter 17](../05-requirements-testing/17-black-box.md).

## Common mistakes

- Chasing 100 % with tests that check nothing.

**In depth:** [background and reference for advanced readers](in-depth/27-test-design.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
