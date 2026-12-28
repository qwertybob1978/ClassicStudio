# 18. White box design: statement and branch coverage: in depth

[Back to the chapter](../18-white-box.md) | [Course index](../README.md)

Welcome. Here you look inside the code and ask what your tests have never reached. We go step by step, including a
criterion that sounds frightening and turns out to be quite friendly on a real function.

## A ladder of criteria

Each step up asks more of your tests and costs more. The ladder helps you choose how high the risk makes you climb.

| Criterion | Requires |
|---|---|
| Function coverage | every function called |
| Statement coverage | every statement executed |
| Branch (decision) coverage | every decision true and false |
| Condition coverage | every single condition true and false |
| MC/DC | each condition shown to change the decision on its own |
| Multiple condition coverage | every combination of conditions |
| Path coverage | every path through the code |

Path coverage is usually impossible with loops. Thomas McCabe's **cyclomatic complexity** (1976), for one function the
number of binary decisions plus one, counts the linearly independent paths and serves as a warning light for functions
that are hard to test. Note that `&&` and `||` are decisions too at the level of machine code, and tools differ in
whether they count them.

## The function under test

This is the function in `flip_engine.h`:

```c
    unsigned char x = cell % FLIP_N, y = cell / FLIP_N;
    unsigned char ex = (unsigned char)(x == 0 || x == 7), ey = (unsigned char)(y == 0 || y == 7);
    unsigned char nx = (unsigned char)(x == 1 || x == 6), ny = (unsigned char)(y == 1 || y == 6);
    if (ex && ey) return FLIP_RULE_CORNER;
    if (nx && ny) return FLIP_RULE_X_SQUARE;
    if ((ex && ny) || (ey && nx)) return FLIP_RULE_C_SQUARE;
```

## MC/DC worked out

**Modified condition/decision coverage** asks, for each condition, for two tests that differ in that condition, keep the
others fixed, and give different outcomes. Take the third decision, `(ex && ny) || (ey && nx)`. Its inputs arrive only
if the two earlier decisions were false.

| Test (column, row) | ex | ny | ey | nx | outcome | shows |
|---|---|---|---|---|---|---|
| A (0, 6) | T | T | F | F | true | |
| B (3, 6) | F | T | F | F | false | ex, with A |
| C (0, 3) | T | F | F | F | false | ny, with A |
| D (1, 0) | F | F | T | T | true | |
| E (1, 3) | F | F | F | T | false | ey, with D |
| F (3, 0) | F | F | T | F | false | nx, with D |

Six tests. The usual minimum for four conditions is five, but it needs one false case to serve two conditions, and the
geometry forbids the combinations that would allow it: a column cannot be both an edge and next to an edge. **Coupled
conditions** of this kind are common, and the criterion has variants (*unique cause*, *masking*) for handling them.

MC/DC is required for the most critical avionics software (Level A in DO-178C). NASA published a practical tutorial by
Hayhurst and colleagues (2001).

## Measuring with gcc

```text
gcc --coverage -std=gnu99 -I src -o test.exe tests/test_flip.c
test.exe
gcov -b test-test_flip.gcda
```

The names of the data files differ between gcc versions. A recent gcc (tried with 16.2) names them after the program
and the source file, here `test-test_flip.gcda` and `.gcno`; older ones use `test_flip`. If `gcov` cannot open the
file, look in the folder for the `.gcda` file. Because the tested code is in a header, `gcov` reports it for the header
file too. `-b` adds branch counts, which refer to branches in the generated code and can look surprising. Compile
without optimisation, or lines may be merged. Coverage is measured on the host; a DOS build with another compiler may
take different paths where integer widths differ.

## Reading the numbers

- Uncovered code is a **question**: a missing test, a missing requirement, dead code, or an error path that is hard to
  provoke.
- Covered code is not tested code: a test with no check still covers.
- Coverage cannot see **missing** code: the forgotten `if` has no statement to cover.
- Targets such as "80 per cent" are easy to game. Inozemtseva and Holmes (2014) found that, once the size of the test
  suite is accounted for, coverage correlates only moderately with the ability to detect faults.

## Data flow and other structural ideas

Data flow testing (Rapps and Weyuker) follows each variable from where it is defined to where it is used, and finds
tests that branch coverage misses. Mutation testing (chapter 14) judges the checks rather than the reach.

## Further reading

- Boris Beizer, *Software Testing Techniques*.
- Kelly Hayhurst and others, *A Practical Tutorial on Modified Condition/Decision Coverage* (NASA, 2001).
- The GCC manual on `gcov`.

## Your next step

Measure the coverage of one test of yours and look at a single line that never ran. Ask why. The answer is more useful
than the percentage.

[Previous in depth](17-black-box.md) | [Back to the chapter](../18-white-box.md) | [Course index](../README.md) | [Next in depth](19-static-testing.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
