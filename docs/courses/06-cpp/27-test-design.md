# 27. Test design: black box, white box, coverage

## Goal

At the end you can choose test cases from the description and from the code, and measure which lines ran.

## Explanation

**Black box** tests come from what the function promises: classes of input and their edges. **White box** tests come
from the code: every condition true and false. Both are in [`solutions/ch27.cpp`](solutions/ch27.cpp) for
`days_in_month`.

**Coverage** says what ran. It does not say the result was checked, or that a case you never thought of works.

**Design lesson: a function that is hard to cover does too much.**

**Coding standard rule.** No code that no test or story needs.

**Testing: `gcov`.**

```
g++ -std=c++98 --coverage ch27.cpp -o ch27
./ch27
gcov ch27-ch27.gcno    (or gcov ch27.cpp, depending on your g++)
```

Open `ch27.cpp.gcov`: `#####` marks a line that never ran.

## Follow along

Comment out `white_box();`, run again with coverage, and find the lines that did not run.

## Exercises

1. Measure the coverage of your calculator tests (chapter 17). *Check:* `apply` fully covered.
2. Find an input that covers every line but would not notice `year % 400` missing.

## Solutions

[`solutions/ch27.cpp`](solutions/ch27.cpp). See also [course 5, chapters 17 and
18](../05-requirements-testing/17-black-box.md).

## What can go wrong

- Chasing 100 % with tests that check nothing.
