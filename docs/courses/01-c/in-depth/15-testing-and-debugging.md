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
