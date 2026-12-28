# 15. Testing and debugging: in depth

[Back to the chapter](../15-testing-and-debugging.md)

Welcome! Testing and debugging are skills you can learn like any other. This page gives you a few more tools and a calm
method for the day when nothing seems to make sense.

## Assertions

`assert(condition)` stops the program with the file and line when the condition is false, and compiles to nothing when
`NDEBUG` is defined. Use it for conditions that indicate a programming error, never for input that may legitimately be
wrong, and never put anything with a side effect inside it.

## Replacing parts at link time

C has no interfaces, but the linker offers one: a test program can link the rules with a **different** file that defines
the same functions, for example a keyboard that plays back a script or a screen that records what was drawn. The games of
the repository are tested on the PC in this way.

## Choosing cases

Test just below, on and just above each boundary: an empty list, one item, the capacity and the capacity plus one; the
first and last cell of a map; the largest and smallest value of a type. Most faults live at edges.

## Undefined behaviour changes with the optimizer

A program that "works without `-ox` and fails with it" usually contains undefined behaviour: an uninitialized variable,
a signed overflow, a write past the end of an array. The optimizer is entitled to assume that such things never happen.
Treat the difference as evidence of a fault in the program before suspecting the compiler.

## Tools on DOS and beyond

You already have most of these. It is worth knowing what each one is good at before you need it:

| Tool | Use |
|---|---|
| `wd` | the Open Watcom debugger: breakpoints, watches, stepping |
| linker map file | turns a crash address into a function name |
| `wdis -s` | assembly listing interleaved with source (build with debug information) |
| compiler warnings at the highest level | the cheapest analysis available |

On the PC, building the same rules with a modern compiler gives access to sanitizers in environments that provide them.

## Lint, then and now

Stephen C. Johnson wrote **lint** at Bell Labs in the late 1970s. The early C compiler checked little, so that it could
stay small and fast, and lint did the careful reading separately. The name is now used for any such tool. Today the
compiler does much of the first lint's work, and newer tools go further.

| Tool | Method | Good at | Watch out for |
|---|---|---|---|
| compiler warnings | looks at each construct | cheap, at every build | little follows values between functions |
| Cppcheck | follows values along paths | bounds, null pointers, overflow | aims for few false alarms, so it misses faults |
| clang-tidy | pattern checks and the Clang static analyser | suspicious constructs, many checks | noisy until you choose the checks |
| `gcc -fanalyzer` | follows paths, for C | leaks, double free, use after free | slower; C++ support is limited |

## Tell the checker about the target

`int` has 16 bits on the Commodore 64 and in 16-bit DOS, and 32 bits on your PC. `1000 * 60` is fine on the PC and
overflows on the old machine. Cppcheck reports it only when you give it a 16-bit description:

```bat
cppcheck --enable=warning --platform=avr8 ticks.c
```

Depending on the installation you may have to give the path of `avr8.xml`. The IDE passes it for 8-bit and 16-bit
machines.

## Living with findings

- Silence one finding with a comment that says why: `// cppcheck-suppress knownConditionTrueFalse`, or
  `// NOLINT(bugprone-branch-clone)` for clang-tidy.
- Keep the chosen checks in a `.clang-tidy` file, so that everybody gets the same answer.
- In a build script use `cppcheck --error-exitcode=1`. Without it Cppcheck ends with 0 even when it found faults.
- On old code, save today's findings as a baseline and refuse new ones. Then reduce the baseline.

## Coverage and sanitizers

`gcov -b` also counts **branches**: both directions of each decision. **Sanitizers**, such as AddressSanitizer and
UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`), watch the program while it runs and stop at the first
bad access. They are available with GCC and Clang on Linux, but not with the MinGW GCC that ClassicStudio uses.

## A method for debugging

Why follow a method? Because guessing feels fast and seldom is. These four steps keep you moving forward.

1. Make the fault happen reliably, with a fixed seed and a written list of steps.
2. Narrow it down: halve the suspect code or the history of changes.
3. State what you expect, then observe what happens; change one thing at a time.
4. Repair the cause, and add the test that would have caught it.

A note on the word: a moth was taped into the log book of the Harvard Mark II computer in 1947 and labelled as the first
actual case of a bug being found. The story helped to popularize the term, but "bug" was already in use for engineering
faults long before.

## Your next step

The next time a fault appears, write down what you expect before you look. It takes a minute and often shows the answer
on its own.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
