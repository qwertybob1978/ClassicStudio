# 12. Templates: in depth

[Back to the chapter](../12-templates.md)

Welcome! Templates let the compiler do your copying for you. On a small machine you will want to know what that costs,
and this page shows you, together with a few tricks to keep it low.

## Instantiation

A template is not code until it is used with arguments; then the compiler **instantiates** it. It needs the definition at
that point, which is why templates live in headers. Each distinct set of arguments yields its own code, and identical
instantiations from different translation units are merged by the linker.

In a small experiment with 16-bit Watcom (small model, size optimization), a ring buffer's `add` and `sum` inlined into a
user function made 41 bytes for `int`; adding the same use for `long` added 57 bytes. In a program limited to 64 KB of
code per segment, such copies add up.

## Keeping templates thin

Move everything that does not depend on the parameter into an ordinary base class, and let the template be a type-safe
shell of small inline functions. PanelsPP's `Signal` uses this shape: `SlotLink` is plain, `MethodSlot<T>` thin.

## Parameters

Besides types, a template may take **constant values**, such as `int Size`, giving buffers of fixed size without the
heap. The compiler can **deduce** the arguments of function templates from the call, without conversions: hence
`clamp_to(1, 0L, 10)` fails.

## Specialization

A class template can be specialized for particular arguments, completely or partially; function templates can only be
specialized completely (overload them instead).

## Error messages and limits

Errors are reported inside the instantiated body, with the chain that led there; read the first line that names your own
file. Compilers differ in their support: PanelsPP's header notes that Open Watcom cannot take a method as a template
argument.

## History

The Standard Template Library, largely the work of Alexander Stepanov and colleagues, was adopted into C++98. It showed
that generic algorithms could be as fast as hand-written ones.

## Your next step

Build your ring buffer with one type, then with two, and compare the program sizes in the map file. Now you have your
own numbers to decide with.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
