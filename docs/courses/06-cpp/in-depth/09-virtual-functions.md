# 9. Virtual functions: in depth

[Back to the chapter](../09-virtual-functions.md)

Welcome! A virtual call feels like magic the first time. Here you can follow it right down to the processor's
instructions, and judge for yourself when it is worth its price.

## The usual implementation

The standard describes behaviour only. In practice each class with virtual functions has one **table** of function
addresses, and each object holds one hidden pointer to it, however many virtual functions there are.

```mermaid
flowchart LR
    O[object: table pointer and members] --> T[table of the class]
    T --> F[area of that class]
```

How much room does that pointer take? Compare the two rows: a second virtual function costs the object nothing. These are
the sizes we measured, in bytes, for a class with a `char` and virtual functions:

| | Watcom 16 small | Watcom 32 | 68000 GCC | x64 GCC |
|---|---|---|---|---|
| one virtual function | 4 | 8 | 6 | 16 |
| two virtual functions | 4 | 8 | not measured | 16 |

## The call, instruction by instruction

For `s.area()` through a reference on the 68000 (GCC, size optimization):

```text
move.l (4,sp),a0      object address
move.l (a0),a1        table pointer
move.l (a1),a1        first entry
jmp (a1)
```

A direct call is a single jump. With the 16-bit Watcom large model both the object pointer and the table entry are far
(four bytes), and the sequence uses `les` and a far indirect call. The cost is two further memory reads and an indirect
branch; the larger cost is usually that the compiler cannot inline.

## Pure virtual functions

`= 0` makes a class abstract. A pure virtual function may nevertheless have a body, which a derived class can call
explicitly; a pure virtual destructor must have one.

## Related matters

You may meet these words in other code and books, so here is what each one means for you.

- A virtual destructor is needed only when deletion happens through the base.
- `override` and `final` (C++11) let the compiler check intent.
- `dynamic_cast` and `typeid` need run-time type information, which PanelsPP does without.
- In C the same mechanism is a structure of function pointers, written and maintained by hand.

## Your next step

Disassemble one virtual call and one ordinary call with `wdis` or `objdump -d`. A few lines of assembly make the whole
idea very concrete.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
