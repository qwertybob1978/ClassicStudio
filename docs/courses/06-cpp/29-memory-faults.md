# 29. Finding memory faults

## Goal

At the end you can find a leak, a write past the end and a double delete.

## Explanation

On DOS there is no protection: a wrong write changes another part of the program and the fault shows later, somewhere
else. So find these on the PC.

| Tool | How |
|---|---|
| Count objects | chapter 6 |
| Watermarks | fill a buffer's surroundings or a stack with a known byte and look later; the Task Manager's "stack free" is one |
| AddressSanitizer (in WSL) | `g++ -g -fsanitize=address,undefined file.cpp && ./a.out` |
| Valgrind (in WSL) | `g++ -g file.cpp && valgrind --leak-check=full ./a.out` |

**Design lesson:** one owner per block, fixed capacities, no pointer arithmetic you can avoid.

**Coding standard rule.** Every index from outside is checked before use.

**Practice: fix the fault and the reason,** then add the test.

**Testing: run the tests under the sanitiser** as part of your build.

## Follow along

[`solutions/ch29.cpp`](solutions/ch29.cpp) is the repaired version of a program with five faults; each comment names
one. Put them back one at a time and see what finds it: a test, the count, the sanitiser.

## Exercises

1. Run your application's tests with `-fsanitize=address` in WSL. *Check:* no reports.
2. Write a stack watermark: fill a `char` array with `0xAA` in a function, and later count how much is untouched.

## Solutions

[`solutions/ch29.cpp`](solutions/ch29.cpp).

## What can go wrong

- MinGW has no AddressSanitizer: use WSL.
