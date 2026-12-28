# 3. Values and types: in depth

[Back to the chapter](../03-values-and-types.md)

Welcome! Numbers look simple until a score turns negative on one machine and not on another. Here you can see what the
standard promises, what our compilers actually do, and how to stay on safe ground.

## Sizes are a property of the compiler

The standard fixes only minimum ranges: `char` at least 8 bits, `short` and `int` at least 16, `long` at least 32.
Why measure? Because this is the only way to know what your compiler really does. These are the sizes we measured with
the compilers used in this project, in bytes:

| | cc65, 6502 | Watcom, 16-bit | Watcom, 32-bit | 68000 GCC | MinGW, x64 |
|---|---|---|---|---|---|
| `int` | 2 | 2 | 4 | 4 | 4 |
| `long` | 4 | 4 | 4 | 4 | 4 |
| data pointer | 2 | 2 (small), 4 (large) | 4 | 4 | 8 |
| `size_t` | 2 | 2 | 4 | not measured | 8 |
| plain `char` | unsigned | unsigned | unsigned | signed | signed |

Two lessons follow. Use `long` for any value that can leave the range -32768 to 32767, and write `unsigned char` when
you mean a byte, because plain `char` changes its signedness from one machine to another. `<stdint.h>` offers exact
widths such as `int16_t`, but it is a C99 header.

## Promotion and conversion

Before arithmetic, types smaller than `int` are **promoted** to `int`. With two `unsigned char` values of 200, the sum is
400 and not 144. It is only the assignment back to a small type that cuts the result.

When signed and unsigned operands of the same size meet, the signed one is **converted to unsigned**. This was
confirmed here with both Watcom and GCC: `-1 < 1u` is false, because -1 becomes the largest unsigned value. Watcom warns
of a related comparison as "result always 0"; keep warnings on.

## Overflow

Unsigned arithmetic wraps modulo 2 to the power of the width, by definition. Signed overflow is **undefined behaviour**:
the compiler may assume that it never happens and optimize accordingly. What you observe is only what one build did. With
the 16-bit Watcom compiler, `200 * 200` computed at run time printed `-25536` in our measurement; do not rely on it.

## Representing negative numbers

Practically all machines use **two's complement**, in which the top bit has a negative weight. C allowed two other
schemes until C23 required two's complement. Division of negative numbers truncates towards zero from C99 onwards:
`-7 / 2` is `-3` and `-7 % 2` is `-1`.

## Byte order

A 16-bit value `0x1234` is stored as `34 12` on a little-endian processor (x86, 6502, Z80) and as `12 34` on a big-endian
one (68000). It matters only when bytes are examined one at a time: files, network protocols and hardware registers.

## Fractions without a coprocessor

The early PC needs a maths coprocessor (8087, 80287 or 80387) or a 486DX for hardware floating point; without one, the library emulates it in software at a
large cost. Games therefore use **fixed point**: an integer that counts fractions. In the common "8.8" format a value
of 1.5 is stored as 384 (1.5 x 256). Addition is ordinary integer addition; multiplication needs a wider intermediate
and a shift:

```c
long product = (long)a * b;
int result = (int)(product >> 8);
```

(Right shifting a negative number is implementation-defined, so check your compiler.) Money is counted in whole pence or
cents for a related reason: binary fractions cannot represent 0.10 exactly, as IEEE 754 floating point shows.

## Your next step

Write a tiny program that prints `sizeof(int)` and the value of a `char` set to 200, and build it with two compilers.
When the answers differ, you will know why.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
