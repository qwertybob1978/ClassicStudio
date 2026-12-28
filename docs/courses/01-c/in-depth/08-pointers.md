# 8. Pointers: in depth

[Back to the chapter](../08-pointers.md)

Welcome! Pointers have a reputation, but they follow a few clear rules. This page collects those rules, including the
special story of near and far pointers on the PC. Take it one section at a time.

## Address, object, type

A pointer value is an address *together with a type*, and the type decides how far `p + 1` moves and how the bytes are
read. Arithmetic is defined only within one array, or one element past its end. A **null pointer** is written `NULL` or
`0` and compares unequal to every object; C does not require that it be stored as all zero bits, though it commonly is.

## Where `const` goes

Why does the position matter? Because `const` protects either what is pointed at or the pointer itself, and you want to
say which one you mean.

| Declaration | May change the value | May change the pointer |
|---|---|---|
| `const char *p` | no | yes |
| `char *const p` | yes | no |
| `const char *const p` | no | no |

Read declarations from the name outwards.

## Function pointers

A function has an address too, and a table of addresses replaces a long `switch`:

```c
typedef void (*Action)(Game *);

static const Action actions[] = { move_left, move_right, fire };

actions[command](&game);
```

Check the index first. This idea, a table of functions that travels with an object, is exactly how C++ compilers usually
implement virtual functions (see [course 6, chapter 9](../../06-cpp/09-virtual-functions.md)).

## Aliasing

The compiler may assume that pointers to unrelated types do not refer to the same object. Reading a `long` through a
`short *` breaks that assumption and is undefined, although simple compilers appear to tolerate it. Access through
`unsigned char *` is always allowed. C99's `restrict` is the opposite promise: that two pointers do not overlap, which
lets the compiler optimize copies.

## Real mode: near, far and huge

An 8086 forms an address as `segment * 16 + offset`, so many pairs name the same byte.

The three kinds trade speed for reach, so it helps to see them side by side:

| Kind | Holds | Range of arithmetic |
|---|---|---|
| near | offset only | one segment |
| far | segment and offset | the offset wraps inside the segment |
| huge | segment and offset | adjusts the segment, at a cost |

Because of the many spellings of one address, comparing far pointers into different segments may not give the answer you
expect; compare linear addresses if it matters. In Open Watcom, `<i86.h>` provides `MK_FP`, `FP_SEG` and `FP_OFF`.

## Common lifetime faults

Returning the address of a local variable, using a block after `free`, and keeping a pointer into a buffer that `realloc`
has moved are three faces of one mistake: the pointer outlived the object. State in a comment who owns each pointer that
is stored.

## Your next step

Declare the three `const` forms from the table and try to break each one. The compiler's messages will fix the rule in
your memory better than any table can.

## Further reading

- Peter van der Linden, *Expert C Programming*, on arrays and pointers.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
