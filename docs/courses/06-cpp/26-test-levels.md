# 26. Test levels and regression

## Goal

At the end you have a test plan that says what is checked at which level.

## Words you need

- **Test level**: how big the piece is that a test checks.
- **Regression**: something that worked before, and does not work now.

## Four levels

| Level | Checks | Here |
|---|---|---|
| Unit | one class | the model tests |
| Integration | classes working together | a window, its model and `FakeBackend` |
| System | the whole program on the machine | DOSBox with a script (chapter 30) |
| Acceptance | what the user asked for | the stories of chapter 25 |

The higher the level, the more the test proves, and the more it costs: it is slower, and when it fails it is harder to
find where the fault is. So have many small tests and only a few big ones. This is called the **test pyramid**:

```mermaid
flowchart TD
    A[few system tests] --> B[some integration tests]
    B --> C[many unit tests]
```

This also says something about design. The more of your program that can be tested at the lowest level, the fewer slow
tests you need. That is one more reason for chapter 17.

## Regression

You change one thing and another breaks. It is one of the most common surprises in programming. The answer is to run
**all** the tests after each change, not only the tests of the part you touched. That only works if they are fast.

When you find a fault that the tests missed, write a test for it first, see it fail, then repair the fault. The same
fault can then never come back without being seen.

[Course 5, chapter 16](../05-requirements-testing/16-levels-types.md) tells more about the theory.

## Follow along

Run `python build.py`. Every solution of this course is checked again. That is a regression run.

## Exercises

1. **Plan.** Write the test plan of your application on one page: what, at which level, and when.
2. **Time.** Measure how long your tests take. *Check:* under ten seconds; if not, split them into two groups.

[Notes on the solutions](solutions/26-test-levels.md)

## Common mistakes

- Testing only by hand. The second time you skip half of it.
- Carrying on while a test fails.

**In depth:** [background and reference for advanced readers](in-depth/26-test-levels.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
