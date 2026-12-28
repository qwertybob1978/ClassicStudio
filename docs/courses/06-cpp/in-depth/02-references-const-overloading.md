# 2. References, const and overloading: in depth

[Back to the chapter](../02-references-const-overloading.md)

Welcome! References and overloading look small, yet the compiler follows careful rules to make them work. Here you can
see those rules, so that a surprising call no longer surprises you.

## What a reference is

A reference is another name for an existing object. It must be initialized, cannot be reseated and cannot be null in a
well-formed program. A function parameter of reference type is usually implemented by passing the address, as compiler
listings show, but the language does not require storage for a reference. A reference *member* does take room: in our
measurement a class with one reference member was 2 bytes with 16-bit Watcom, 4 with 32-bit Watcom and 8 with 64-bit GCC.

A reference to a local variable that has gone out of scope is as dangerous as a dangling pointer.

## `const` in depth

`const T &` accepts temporaries: `print(Text("x"))` works with a `const` reference and not with a plain one. A `const`
member function promises not to change the object, and the promise is checked transitively for members, though not for
what member pointers point to. `mutable` allows a member to change even so, for caches and counters. `const_cast` removes
the qualifier; writing to an object that was *defined* `const` is undefined.

## Overload resolution

Why should you care? When two functions could both take your value, these ranks decide which one runs. The compiler
ranks each argument conversion:

| Rank | Examples |
|---|---|
| exact match | identical types, adding `const` to a reference |
| promotion | `char` or `short` to `int`, `float` to `double` |
| standard conversion | `int` to `long`, `char` to `long`, derived pointer to base |
| user-defined conversion | a converting constructor |

A promotion beats a conversion, and two conversions of equal rank are **ambiguous**. With `g(int)` and `g(const char *)`,
the call `g(0)` chose `g(int)` in our test, although `0` is also a null pointer constant. This is one motivation for
`nullptr` in C++11. `char`, `signed char` and `unsigned char` are three distinct types for overloading.

## Default arguments

Default values are filled in at the **call site**, from the declaration visible there. With virtual functions this
surprises: the function is chosen by the object's type, but the default by the static type. In our test a call through a
base reference ran the derived function with the base's default value. Do not redeclare defaults in derived classes.

## Name mangling and `extern "C"`

Overloading requires the parameter types to become part of the symbol name. `extern "C"` turns this off for the functions
it covers, which therefore cannot be overloaded.

## Your next step

Write two overloads, call them with a `char`, an `int` and a `long`, and predict each result before you run it. Any
wrong guess is a lesson you will keep.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
