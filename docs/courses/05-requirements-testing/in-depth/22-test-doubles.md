# 22. Test doubles and design for testability: in depth

[Back to the chapter](../22-test-doubles.md) | [Course index](../README.md)

Welcome. When a clock, a keyboard or a disc gets in the way of a test, you can stand something simpler in its place.
The names confuse many people at first, so we begin there.

## The five kinds

You need the names mainly to say what a double is for. In daily work a stub and a fake already take you a long way.

Gerard Meszaros coined **test double** (after the stunt double) as the general word:

| Kind | Does | Example |
|---|---|---|
| Dummy | fills a parameter and is never used | a null callback |
| Stub | returns prepared answers | a clock that always says 1000 |
| Spy | a stub that also records calls | counts how often the screen was drawn |
| Mock | is told what calls to expect and fails otherwise | "`write` once with these bytes" |
| Fake | works, in a simplified way | a file system in memory |

Martin Fowler's article "Mocks Aren't Stubs" explains the underlying distinction: **state verification** (look at the
result) against **behaviour verification** (look at the calls). The mock idea was described by Mackinnon, Freeman and
Craig in "Endo-Testing" (2000).

## Techniques in C

C has no interfaces built in, so here are the ways to make room for a double, and what each one costs.

**Function pointers**, as in the chapter, chosen at run time. **Link substitution**: the production file `clock.c` and a
test file `clock_fake.c` implement the same header; the test build links the second. No cost in the product.
**Preprocessor**: `-Dread=fake_read`, powerful and easy to misuse (the engine of this repository redirects file calls
with macros for one platform). A **table of function pointers** bundles a whole interface, as an object would.

## A fake keyboard

This sketch is not built by the course tests:

```c
typedef int (*KeyFunction)(void *context);

typedef struct { const char *keys; } Script;

static int script_key(void *context)
{
    Script *script = context;
    return *script->keys ? *script->keys++ : 27;
}
```

It returns Escape when the script ends, so a program waiting for input cannot hang the test. The `context` pointer
avoids global variables.

## Time and randomness

Never let a test depend on the real clock: waiting is slow and results vary. Inject the time, as `clock.c` does. Check
the edges (59 and 60 seconds). Think about wrap-around: the BIOS tick counter of a PC restarts at midnight, and a 32-bit
millisecond counter wraps after about 49.7 days. Unsigned subtraction `now - started` stays correct across one wrap;
comparing `now >= started + limit` does not. A fake clock can put the test right at the wrap, which is otherwise
impractical.

For randomness, fix the seed, or inject the deck: then a test decides which card comes next.

```mermaid
sequenceDiagram
  participant Test
  participant Game
  participant Keys as Fake keys
  Test->>Keys: prepare script
  Test->>Game: run
  Game->>Keys: read key
  Keys-->>Game: next key
  Game-->>Test: final state
```

The diagram shows a test preparing the fake, running the game, the game reading keys from the fake, and the test
receiving the state to check.

## Design for testability

Separate **deciding** from **doing**: let a function compute what should be drawn, and a thin layer draw it. Pass
dependencies in. Keep input and output at the edges. These are the same habits that make code portable to another
machine; in this repository the engines that draw nothing are what allow host tests.

## When doubles hurt

- A double encodes your belief about the real part. If the belief is wrong, tests pass and the product fails. Check the
  double against the real thing with a shared **contract test** (chapter 23).
- Tests full of expectations repeat the implementation and break at every refactoring.
- Mocking what you do not own (an operating system interface) is fragile; wrap it in your own small interface and double
  that.

## Further reading

- Gerard Meszaros, *xUnit Test Patterns*.
- Martin Fowler, "Mocks Aren't Stubs" and "TestDouble" at martinfowler.com.
- James Grenning, *Test-Driven Development for Embedded C*.

## Your next step

Find one place where your code reads the time or a key directly, and pass it in instead. Then write the test that was
impossible before. It is a very satisfying moment.

[Previous in depth](21-tdd.md) | [Back to the chapter](../22-test-doubles.md) | [Course index](../README.md) | [Next in depth](23-integration.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
