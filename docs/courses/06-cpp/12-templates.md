# 12. Templates

## Goal

At the end you can write a container once and use it for several types.

## Words you need

- **Template**: a pattern from which the compiler writes a class or a function for a given type.
- **Type parameter**: the `T` in `template <class T>`, filled in when you use it.
- **Container**: an object that holds other values, such as a list or a ring.

## The problem

You want a list of the last five scores. Later you want a list of the last five names. The code is the same; only the
type of the items differs. Copying the code means that a bug must be repaired twice.

## A template

<!-- quote: docs/courses/06-cpp/solutions/ch12.cpp -->
```cpp
template <class T, int Size> class Ring
{
```

Read it as: "`Ring` is a class for some type `T` and some number `Size`". `Ring<int, 2>` is a ring of two whole numbers.
The compiler writes that class for you when you use it. This is why the whole template must be in a header file: the
compiler needs to see it where you use it.

PanelsPP has `pp::Text<N>` and `pp::List<T, N>` (`platforms/panelspp/include/pp/list.hpp`). They have a fixed size: no
memory is asked for while the program runs, and nothing can overflow.

## The price: code size

`Ring<int, 2>` and `Ring<long, 2>` are two copies of the code in your program. On a small machine that matters. So keep
templates small, and put everything that does not depend on `T` in an ordinary base class.

Our rule: **a template is small and kept in a header.** And do not give a member function pointer as a template argument:
Open Watcom cannot do it. (Chapter 13 shows the way around.)

## Removing duplication

Two containers that differ only in type are one template. Removing copies of the same code is one of the most useful
refactorings there is: each rule then lives in one place.

## One test for several types

A test can be a template too. `check_ring<T>` runs the same checks for `int`, `char` and `long`. These are
**parameterised cases**.

## Follow along

1. Run `python build.py 12`. You see `14 checks, 0 failed`.
2. Add `check_ring<const char *>("a", "b", "c");`. What does `==` compare there: the letters, or the addresses?

## Exercises

1. **Clear and contains.** Add `void clear()` and `bool contains(const T &value) const`. *Check:* for two types.
2. **Stack.** Write `Stack<T, Size>` with `push`, `pop` and `empty`. *Check:* `push` on a full stack returns `false`.

[Solutions](solutions/12-templates.md)

## Common mistakes

- Very long error messages. Read the first line that names **your** file.
- `clamp_to(1, 0L, 10)` does not compile: `T` cannot be `int` and `long` at once.
- Putting a template's functions in a `.cpp` file. Then the linker cannot find them.

**In depth:** [background and reference for advanced readers](in-depth/12-templates.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
