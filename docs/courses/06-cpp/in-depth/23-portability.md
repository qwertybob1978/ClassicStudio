# 23. Portability: in depth

[Back to the chapter](../23-portability.md)

Welcome! Your program now has a chance to run on more than one machine. Here you can see what may differ, with numbers
from our own compilers, and how to stay prepared.

## What the standard leaves open

Why learn these three words? Because they tell you how much you can rely on what you saw on your own machine.

| Category | Meaning | Example |
|---|---|---|
| implementation-defined | the compiler chooses and documents | the size of `int`, signedness of `char` |
| unspecified | one of several outcomes, not documented | order of evaluating arguments |
| undefined | no requirement at all | signed overflow, reading past an array |

## Measured differences between our targets

Each row is a way in which code that works on your PC can fail elsewhere. Sizes are in bytes.

| | cc65 | Watcom 16 | Watcom 32 | 68000 GCC | x64 GCC |
|---|---|---|---|---|---|
| `int` | 2 | 2 | 4 | 4 | 4 |
| pointer (data) | 2 | 2 or 4 | 4 | 4 | 8 |
| plain `char` | unsigned | unsigned | unsigned | signed | signed |
| `enum` of two values | 1 | 1 | 1 | 4 | 4 |
| `wchar_t` (C++) | not measured | 2 | 2 | 4 | 2 |

## Alignment traps

The original 68000 raises an **address error** when a word or long word is read from an odd address; the 68020 and later
permit it. An 8086 merely runs slower. Code that casts a byte pointer to `long *` can therefore work on one machine and
crash on another. Assemble values byte by byte.

## Layers

```mermaid
flowchart TD
    A[portable rules] --> B[platform interface]
    B --> C[one implementation per machine]
```

Keep conditional compilation (`#ifdef`) in the lowest layer, one file per platform where possible, instead of scattering
it through the logic.

## Fixed-width types

`<stdint.h>` is not part of C++98. A small header with `typedef`s chosen per compiler, checked by a compile-time
assertion, is the usual substitute:

```cpp
typedef char check_long[sizeof(long) >= 4 ? 1 : -1];
```

## Your next step

Search your code for `int` and ask of each one: can it pass 32767? A short afternoon now saves a long hunt on the other
machine.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
