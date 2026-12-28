# 22. Using a C library from C++: in depth

[Back to the chapter](../22-using-c-libraries.md)

Welcome! A great deal of good code is written in C, and you can use all of it. This page shows you the small details
that make the meeting of the two languages go smoothly.

## Headers for both languages

A C header can serve both compilers:

```c
#ifdef __cplusplus
extern "C" {
#endif

struct stack_c *stack_c_new(int capacity);
void stack_c_free(struct stack_c *s);

#ifdef __cplusplus
}
#endif
```

`extern "C"` affects **linkage** (names and calling convention), not the language of the code inside: C++ rules for types
still apply when the header is compiled as C++.

## Differences that bite

These are the ones you are most likely to meet when a C header or C code goes through a C++ compiler.

| Matter | Consequence |
|---|---|
| `void *` needs a cast in C++ | `static_cast<T *>(malloc(n))` in shared code |
| `sizeof('a')` is 1 in C++ | do not rely on it |
| C headers may use names such as `class` or `new` | they will not compile as C++ |
| `bool` in C may be a different type | use `int` across the boundary |

## Callbacks

A C library accepts a function pointer and usually a `void *` context. Pass a free (or static member) function and the
object's address:

```cpp
extern "C" void on_done(void *context)
{
    static_cast<Player *>(context)->finished();
}
```

An exception must never travel through C frames.

## Handles and ownership

Wrap each handle in a class with a destructor and no copying. Provide one function that releases ownership when the
handle must be passed on, and document which functions of the library keep the pointers they are given.

## Calling conventions

Under DOS compilers, libraries may be built with register or stack conventions; a mismatch shows as wild parameter values.
Check the header's pragmas and the compiler switches the library was built with.

## Your next step

Take a small C module of your own, add the `__cplusplus` lines to its header and use it from C++. It is a satisfying
ten minutes.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
