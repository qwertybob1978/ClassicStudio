# 23. Portability: in depth

[Back to the chapter](../23-portability.md) | Reference material for advanced readers.

## What the standard leaves open

| Category | Meaning | Example |
|---|---|---|
| implementation-defined | the compiler chooses and documents | the size of `int`, signedness of `char` |
| unspecified | one of several outcomes, not documented | order of evaluating arguments |
| undefined | no requirement at all | signed overflow, reading past an array |

## Measured differences between our targets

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

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
