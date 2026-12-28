# 26. Test levels and regression

## Goal

At the end you have a test plan that says what is checked at which level.

## Explanation

| Level | Checks | Here |
|---|---|---|
| Unit | one class | the model tests |
| Integration | classes together | a window with its model and `FakeBackend` |
| System | the whole program on the machine | DOSBox with a script (chapter 30) |
| Acceptance | what the user asked for | the stories of chapter 25 |

**Regression**: something that worked stops working. Run all tests after every change; that is why they must be fast.
[Course 5, chapter 16](../05-requirements-testing/16-levels-types.md) has the theory.

**Design lesson:** the more you can test at a low level, the fewer slow tests you need.

**Coding standard rule.** A fault found later gets a test before it gets a fix.

**Practice: all tests pass before you go on.**

**Testing: the pyramid.** Many unit tests, some integration tests, few system tests.

## Follow along

Run `python build.py`: every solution of this course is a regression suite of its own.

## Exercises

1. Write the test plan of your application on one page: what, at which level, when.
2. Time your tests. *Check:* under ten seconds, or split them.

## What can go wrong

- Only testing by hand: the second time you skip half.
