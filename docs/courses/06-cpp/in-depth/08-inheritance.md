# 8. Inheritance: in depth

[Back to the chapter](../08-inheritance.md) | Reference material for advanced readers.

## Substitutability

Barbara Liskov discussed subtyping in a 1987 address, and Liskov and Wing formulated it precisely in 1994: a subtype must
be usable wherever its supertype is, preserving the supertype's guarantees. In contract terms, an override may **require
no more** and **promise no less** than the function it replaces. The square-as-rectangle example fails on the promise that
width and height vary independently.

## Three kinds of inheritance

| Form | Public members of the base become | Meaning |
|---|---|---|
| `public` | public | is a |
| `protected` | protected | rarely used |
| `private` | private | implemented in terms of |

Private inheritance is nearly always better written as a member.

## Layout

With single inheritance the base part normally comes first, so a pointer to the derived object is also the address of its
base. We measured a base with an `int` plus a derived `int`: 4 bytes with 16-bit Watcom, 8 with 32-bit compilers and x64.

With **multiple inheritance** the second base lies at an offset, and converting a pointer adjusts it. In our test with two
`int` bases the second was 2 bytes from the start with 16-bit Watcom and 4 with GCC. It follows that a C-style cast
through `void *` can yield a wrong address. A **diamond** (two bases sharing a grandparent) needs virtual base classes,
which add indirection; this course does not use them.

## Slicing and hiding

Copying a derived object into a base object keeps only the base part. A derived member function hides **every** base
function of the same name, whatever their parameters; `using Base::name;` brings them back.

## Fragile base classes

A change to a base class can silently alter the behaviour of derived classes that relied on which of its functions call
which. It is a main argument for composition, and for keeping base classes small and documented.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
