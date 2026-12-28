# 29. Finding memory faults

## Goal

At the end you can find a leak, a write past the end of an array, and a double delete.

## Words you need

- **Leak**: memory that is taken and never given back.
- **Out of bounds**: reading or writing before the start or after the end of an array.
- **Sanitiser**: an option of the compiler that adds checks to your program which run with it.

## Why these faults are hard

MS-DOS does not protect memory. A write past the end of an array changes whatever lies there: another variable, or a
note the heap keeps for itself. The program goes wrong later, somewhere else. So find these faults on your PC, where
tools can watch.

```mermaid
flowchart LR
    A[wrong write] --> B[other data is damaged]
    B --> C[program runs on]
    C --> D[crash far from the cause]
```

## Ways to find them

| Way | How |
|---|---|
| Count objects | a counter in each class, or one for blocks (chapter 6) |
| Watermarks | fill the space around a buffer with a known byte and look later |
| AddressSanitizer, in WSL | `g++ -g -fsanitize=address,undefined file.cpp && ./a.out` |
| Valgrind, in WSL | `g++ -g file.cpp && valgrind --leak-check=full ./a.out` |

MinGW on Windows has no AddressSanitizer, so use WSL, the Linux system inside Windows.

[`solutions/ch29.cpp`](solutions/ch29.cpp) is a repaired program that had five faults. A comment names each:

<!-- quote: docs/courses/06-cpp/solutions/ch29.cpp -->
```cpp
        if (count_ >= CAPACITY) return false; // fault: > instead of >= wrote past the array
```

The best protection is in the design: one owner for each block, a fixed capacity, and as little arithmetic with
addresses as possible. Check every index that comes from outside. After you find a fault, ask why it was possible, and
add the test.

## Follow along

1. Run `python build.py 29`. You see `9 checks, 0 failed`.
2. Put the faults back one at a time. What finds each one: a check, the block count, or the sanitiser?

## Exercises

1. **Sanitiser.** Run your application's tests with `-fsanitize=address` in WSL. *Check:* no reports.
2. **Stack mark.** Fill a `char` array with `0xAA` in a function, and later count how much is still untouched.

[`solutions/ch29.cpp`](solutions/ch29.cpp) and [notes](solutions/29-memory-faults.md)

## Common mistakes

- "It did not crash, so it is right." A wrong write often does no harm the first time.

**In depth:** [background and reference for advanced readers](in-depth/29-memory-faults.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
