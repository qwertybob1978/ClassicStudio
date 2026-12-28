# 4. Conditions and loops: in depth

[Back to the chapter](../04-conditions-and-loops.md)

Welcome! You already write conditions and loops every day. This page shows you the fine print: what C promises about the
order of things, the traps that catch experienced programmers too, and what the compiler makes of your `switch`.

## Truth in C

A condition is true when its value is not zero. C99 added `_Bool` and `<stdbool.h>`; before that, `int` served.
Comparisons yield exactly 0 or 1.

`&&` and `||` evaluate from left to right and stop as soon as the answer is known. This *short circuit* is guaranteed, and
is what makes `p != NULL && p->lives > 0` safe. There is also a **sequence point** after the left operand, so its side
effects are complete before the right one runs. Most other operators give no such promise: in `f() + g()` either call may
happen first.

## Classic traps

Each of these compiles happily and then surprises you, which is exactly why they are worth learning by heart.

- `if (x = 0)` assigns and is always false. Compilers warn when asked; keep warnings as errors.
- A *dangling `else`* belongs to the nearest unmatched `if`, whatever the indentation suggests. Braces remove the doubt.
- A `switch` **falls through** from one `case` to the next unless it meets `break`, `return` or `goto`. Comment the
  intentional cases.
- `for (i = n - 1; i >= 0; --i)` never ends when `i` is unsigned, because an unsigned value is never below zero.

## How a switch is compiled

A compiler may translate a `switch` into a chain of comparisons or into a **jump table**, an array of code addresses
indexed by the value. Tables suit dense ranges and take constant time; comparisons suit a few scattered values. Which
one your compiler chose is visible with `wdis`.

## Loop cost on small processors

On an 8086 the `loop` instruction decrements `CX` and jumps while it is not zero, and most processors can test for zero
more cheaply than for an arbitrary limit. A loop that counts down to zero may therefore be a little faster. Measure
before rewriting clear code for this; a modern optimizer often does it unaided.

## Curiosities with a purpose

**Duff's device** interleaves a `switch` with a loop to unroll it; it is legal C and hard to read, and is mainly of
historical interest. **`goto`** has one respectable use in C: jumping forward to a single clean-up point when a function
has several things to release.

```c
    buffer = malloc(size);
    if (buffer == NULL) goto done;
    file = fopen(name, "rb");
    if (file == NULL) goto free_buffer;
    /* ... */
    fclose(file);
free_buffer:
    free(buffer);
done:
    return result;
```

## Your next step

Pick one trap from the list, write it on purpose in a test program and switch on all warnings. Check whether your
compiler notices. Then you know how far you can trust it.

## Further reading

- Peter van der Linden, *Expert C Programming*.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
