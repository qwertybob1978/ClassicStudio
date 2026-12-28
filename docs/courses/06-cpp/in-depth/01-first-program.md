# 1. The first C++ program: in depth

[Back to the chapter](../01-first-program.md)

Welcome! You have written your first C++ program. If you are curious about where the language comes from and why it
differs from C in small ways, you are in the right place. Read as much as you enjoy; the course does not depend on it.

## Origins

Bjarne Stroustrup began "C with Classes" at Bell Labs in 1979; the name C++ followed in 1983. His aim was to add the
means of organizing large programs while keeping C's efficiency and its closeness to the machine. The language was first
standardized in 1998 (C++98), corrected in 2003, and then revised from 2011 onwards at intervals of three years. His book
*The Design and Evolution of C++* explains the reasons behind many choices.

An early implementation, **Cfront**, translated C++ into C. That is still a useful mental model: a member function is an
ordinary function that receives the object's address as an extra argument.

## The zero-overhead principle

A guiding rule of the design is often stated so: you do not pay for what you do not use, and what you do use you could not
reasonably write better by hand. It explains why nothing is virtual unless you ask, why there is no garbage collector and
why array access is unchecked. The principle has limits: exceptions and run-time type information can cost space even
when a program hardly uses them, which is why small machines commonly disable them.

## How C++ differs from C in small things

These are worth knowing because the same line can mean something else in the two languages, and you may well move code
from one to the other.

| Matter | C | C++ |
|---|---|---|
| `sizeof('a')` | the size of `int` (2 on 16-bit targets, 4 on 32-bit) | 1 |
| `f()` in a declaration | unspecified parameters (before C23) | no parameters |
| `void *` to `T *` | implicit | needs a cast |
| `const` at file scope | external linkage | internal linkage |
| `struct` tag | needs `struct` or a `typedef` | is a type name |

The first line was measured with our compilers.

## The standard library and small machines

`<iostream>` is type-safe and extensible, but it brings formatting, locale support and static objects with it, and the
result can be very large for a machine with a few hundred kilobytes. PanelsPP and the course use no standard library;
`printf` serves for output. Measure with your own compiler before generalizing: compare the size of a program that prints
one line each way.

## The compilers of this project

Open Watcom (`wpp` for 16-bit, `wpp386` for 32-bit) builds for DOS; GCC builds for the PC and, in different versions,
for the Amiga and the classic Macintosh. Their objects cannot be linked together, because name decoration differs: for a
function taking `const Shape &`, Watcom produced a name of the form `W?by_virtual$N(RNX$Shape$$)I`, and GCC 6.5
`__Z10by_virtualRK5Shape`.

## Your next step

Build the same one-line program with `printf` and with `<iostream>` and compare the file sizes. Measuring it yourself is
the best start for every later question about cost.

## Further reading

- Stroustrup, *The C++ Programming Language*.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
