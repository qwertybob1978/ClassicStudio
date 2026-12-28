# 5. Functions and header files: in depth

[Back to the chapter](../05-functions-and-headers.md)

Welcome! A function call looks free in your source file, but on a small machine it uses stack, and the stack is small.
Here you learn what a call costs, how headers came to look as they do, and when a macro bites.

## What a call costs

A call pushes the return address, sets up a **stack frame** for parameters and local variables, and returns a result
(usually in a register). Parameters are passed **by value**: the function receives copies.

```mermaid
flowchart TD
    A[main: its locals] --> B[money_clamp: parameters and return address]
    B --> C[next call would go here]
```

The stack is small under DOS. In our measurement a small-model program built with Open Watcom received a stack of
**2048 bytes** by default (read from the linker's map file). A local array of a few kilobytes, or deep recursion, can
overrun it and corrupt whatever lies below. A larger stack is requested at link time, for example with `wcl -k8k` or the
linker directive `option stack=8k`. Watcom inserts stack checks into functions unless `-s` is given.

## Prototypes and history

Before C89 a function could be declared without its parameter types, and the compiler guessed. A **prototype** lets it
check and convert the arguments. C99 also removed "implicit `int`", by which a missing type meant `int`. Treat "no
prototype found" as an error.

In C, `void f();` declares a function with *unspecified* parameters (until C23), whereas `void f(void);` says that it
takes none. In C++ both mean none.

## Linkage

A function or file-scope variable has **external linkage**: other files may use it by name. `static` gives it **internal
linkage**: it is private to its file. Making everything `static` unless another file needs it keeps modules honest, and
lets the compiler inline and discard freely.

## Include guards

The `#ifndef` / `#define` / `#endif` pattern stops a header from being processed twice in one translation unit. The line
`#pragma once` does the same and is widely supported, but is not part of the standard.

## Macros are not functions

```c
#define MAX(a, b) ((a) > (b) ? (a) : (b))
```

The parentheses are essential, and even so `MAX(i++, j)` may increment `i` twice, because a macro copies its argument
text. A `static` function has none of these hazards; `inline` (C99) asks the compiler to expand it in place.

## Recursion

Recursion is natural for trees and flood fills, and dangerous on a 64 KB stack segment. A flood fill over a large map is
better written with an explicit array of cells still to visit, whose size you choose.

## Your next step

Ask your linker for a map file and find the size of your stack. Then estimate the deepest chain of calls in your game.
If the two numbers are close, you have just saved yourself a very puzzling crash.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
