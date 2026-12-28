# 12. Templates

## Goal

At the end you can write a container once and use it for several types.

## Explanation

```cpp
template <class T, int Size> class Ring { T items_[Size]; ... };
Ring<int, 2> scores;
```

The compiler writes a version for each set of arguments you use. The code is in the header. PanelsPP has `pp::Text<N>`
and `pp::List<T, N>` (`platforms/panelspp/include/pp/list.hpp`): fixed capacity, no heap, no overflow.

**Design lesson: generic containers.** How a list works has nothing to do with what is in it.

**Memory: code size.** `Ring<int, 2>` and `Ring<long, 2>` are two copies of the code. Keep templates small; put what
does not depend on `T` in a plain base class.

**Coding standard rule.** A template is small and kept in a header. Do not pass a member function pointer as a
template argument: Open Watcom cannot do it.

**Practice: remove duplication.** Two containers that differ only in type are one template.

**Testing: parameterised cases.** Write the test as a template and run it for each type.

## Follow along

Run `python build.py 12`. Add `check_ring<const char *>("a", "b", "c")`: what does `==` compare there?

## Exercises

1. Add `void clear()` and `bool contains(const T &value) const`. *Check:* for two types.
2. Write `Stack<T, Size>` with `push`, `pop` and `empty`. *Check:* `push` on a full stack returns false.

## Solutions

[`solutions/ch12.cpp`](solutions/ch12.cpp).

## What can go wrong

- Very long error messages. Read the first line that names your file.
- `clamp_to(1, 0L, 10)` does not compile: `T` cannot be two types.
