# 23. The same program on the Amiga: portability

## Goal

At the end you can say which parts of your program depend on the machine, and keep those parts small.

## Words you need

- **Portable**: a program that can be moved to another machine with little work.
- **Byte order**: whether the low or the high byte of a number comes first in memory.

## What differs

The PanelsPP programs also run on Amiga Panels (`PANELSPP=1`, see the
[Panels manual](../../userManual.md#amiga-panels)). The window classes do not change. Other things do:

| | MS-DOS, 8088 | Amiga, 68000 |
|---|---|---|
| Size of `int` | 2 bytes | depends on the compiler, often 4 |
| Byte order | low byte first | high byte first |
| Screen | Hercules, CGA, VGA | colour or black and white |
| File names | 8 + 3 characters | long |

```mermaid
flowchart TD
    A[your windows and models] --> B[PanelsPP]
    B --> C[DOS backend]
    B --> D[Amiga backend]
    B --> E[fake backend for tests]
```

Only the boxes at the bottom know a machine. That is why a new machine costs a new backend, not a new program.

## Say what you need

C++ only promises that `int` holds at least numbers up to 32767. If a value can be larger, write `long`, which has at
least 4 bytes. Do not count on what your PC does.

## Save numbers byte by byte

If you write a number to a file as it lies in memory, the Amiga reads the bytes the other way round. So choose an order
and write each byte yourself:

<!-- quote: docs/courses/06-cpp/solutions/ch23.cpp -->
```cpp
// A saved score is four bytes, low byte first, on every machine.
void put_u32(unsigned char *out, unsigned long value)
{
    for (int i = 0; i < 4; ++i) out[i] = static_cast<unsigned char>((value >> (8 * i)) & 0xFF);
}
```

`>> (8 * i)` moves the wanted byte to the bottom, and `& 0xFF` cuts off the rest. This gives the same file on every
machine. The same is true for whole structures: never write one to a file as it is, because compilers may add empty
bytes between the members.

## Build for every machine, often

Do not wait until the end to try the other machine. Build for all of them often: this is **continuous integration**
(chapter 33). Model tests run on the PC; then each target is built and looked at.

## Follow along

1. Run `python build.py 23`. You see `4 checks, 0 failed`.
2. Build one example for DOS with `platforms/panelspp/build-dos.ps1`.

## Exercises

1. **Too small.** Find every `int` in your model that can pass 32767.
2. **Same file.** Write and read your application's file with the byte functions.

[`solutions/ch23.cpp`](solutions/ch23.cpp) and [notes](solutions/23-portability.md)

## Common mistakes

- "It works on my PC": `int` is 4 bytes there. Build for DOS early, with `wpp -wx -we`.

**In depth:** [background and reference for advanced readers](in-depth/23-portability.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
