# 20. Unit testing C on the host: in depth

[Back to the chapter](../20-unit-testing.md) | [Course index](../README.md)

Welcome. You do not need a large framework to start: a check, a counter and a result code will do. Here you will learn
what makes such tests pleasant to keep, and what to watch for when the target is a small machine.

## The xUnit family

Kent Beck described a test framework for Smalltalk (SUnit) in the 1990s; with Erich Gamma he wrote **JUnit** for Java
around 1997, and the pattern spread: fixtures (set up, tear down), test cases, suites, assertions, a runner and a report.
For C there are Unity, CUnit, Check, CMocka and CppUTest, among others. A home-grown macro is perfectly respectable:

```c
#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures; \
        } \
    } while (0)
```

The `do ... while (0)` wrapper makes the macro behave as one statement after `if`. Unlike `assert`, it continues after a
failure and is not removed by `NDEBUG`.

## The shape of a test

Why the same shape every time? Because you will read a failing test long after you wrote it, and a familiar shape is
quick to understand.

**Arrange, act, assert** (or given, when, then). One behaviour per test, named for the behaviour, not for the function.
Gerard Meszaros calls the steps the *four-phase test*, adding teardown. A useful set of properties is remembered as
**FIRST**: fast, isolated, repeatable, self-validating and timely.

Properties of a good failure message: which case, what was expected, what came out. `check("R2 even count", x == 3.5)`
says which; printing `x` as well saves a debugging session.

## Table-driven tests

```c
static const struct { const char *formula; double expected; } cases[] = {
    { "=MEDIAN(A1:A3)", 3.0 },
    { "=MEDIAN(A1:A5)", 3.5 },
};
```

A loop runs the rows; adding a case is one line. Watch the diagnosis: print the row that failed.

## Testing C that was not built for it

Older C code was often not written with tests in mind. You can still test it, and these are the usual obstacles.

- **`static` functions** have internal linkage. The chapter 21 test includes `sheet.c` itself to reach them and the
  internal state. This is effective and couples the test to internals; prefer the public interface when it suffices.
- **Global state** survives between tests. Call an initialiser (`ss_init`) at the start of each group, or run groups as
  separate programs.
- **Hardware access** (video memory, ports, interrupts) must sit behind a small interface that the host build replaces
  (chapter 22).

## Seams

Michael Feathers (*Working Effectively with Legacy Code*) calls a place where behaviour can be changed without editing
the code there a **seam**. C offers three: the *preprocessor* (redefine a name), the *linker* (link a different object
file) and *function pointers*.

## Host is not target

| Difference | DOS 16-bit | PC host | Effect |
|---|---|---|---|
| `int` | 2 bytes | 4 bytes | overflow appears only on the target |
| pointer | 2 or 4 bytes | 8 bytes | pointer arithmetic, structure sizes |
| alignment | 2 here | 4 or 8 | file formats written as structures break |
| plain `char` (Watcom against MinGW) | unsigned | signed | comparisons with values above 127 |

So host tests are for logic, and a smaller set must still run on the target or an emulator. James Grenning's *dual
targeting* does both from one source.

For floating point, compare with a tolerance unless the values are exact. The chapter's `3.5` is exact in binary
floating point; `0.1 + 0.2 == 0.3` is false.

## A test that never failed

Watch each new test fail once. Common silent passers: a test function that is written and never called; a check on the
wrong variable; a `main` that returns 0 regardless.

## Further reading

- James Grenning, *Test-Driven Development for Embedded C*.
- Gerard Meszaros, *xUnit Test Patterns*.
- Michael Feathers, *Working Effectively with Legacy Code*.

## Your next step

Write one test for one function today and make it fail on purpose. Then make it pass. You now have a test that you can
trust, and the next one is much easier.

[Previous in depth](19-static-testing.md) | [Back to the chapter](../20-unit-testing.md) | [Course index](../README.md) | [Next in depth](21-tdd.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
