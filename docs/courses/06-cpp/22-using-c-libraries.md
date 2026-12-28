# 22. Using a C library from C++

## Goal

At the end you can call C code from C++, and give it a safe C++ face.

## Words you need

- **Name mangling**: the C++ compiler adds the types of the parameters to a function's name.
- **Linkage**: how a name is written in the compiled file, so that the linker can find it.
- **Wrapper**: a class that stands around other code and makes it easier and safer to use.

## One language, two kinds of names

You may write two C++ functions called `print`, one for an `int` and one for text (chapter 2). The linker needs
different names for them, so the compiler makes the types part of the name. A C compiler does not do this. So C++ must
be told that a function was compiled as C:

```cpp
extern "C" {
#include "stack_c.h"
}
```

Without it the linker reports `undefined reference` for a function that is plainly there.

## Wrap, do not rewrite

The C code has been used and tested. Writing it again in C++ adds new faults and gives nothing back. Instead, a small
class owns the C handle, checks what it is given, and frees it:

<!-- quote: docs/courses/06-cpp/solutions/ch22.cpp -->
```cpp
    ~IntStack()
    {
        stack_c_free(stack_);
    }
```

```mermaid
classDiagram
    class IntStack {
        -stack_c stack_
        +push(value) bool
        +pop(value) bool
    }
    class stack_c {
        +int count
        +int capacity
    }
    IntStack *-- stack_c : owns
```

The copy constructor and the copy assignment are private. Two objects that free the same handle would crash (chapter 7).

The C++ spreadsheets do exactly this: the engine `sheet.c` is used unchanged, and only the screen is C++
(`platforms/cpp/apps/spreadsheet`). The Tune Deck does the same with the music engine.

Before you wrap old code, read it. In Extreme Programming everyone in the team may change every part, and that includes
the parts you did not write. Write your tests against the wrapper: they say what your program expects from the library.

## Follow along

1. Run `python build.py 22`. You see `6 checks, 0 failed`.
2. In the solution the "C library" is in the same file, to keep it short. In a real program it is a `.c` file, built
   with `gcc`, and linked with your C++ files by `g++`.

## Exercises

1. **Two files.** Move the C functions to `stack_c.c` and `stack_c.h` and build both ways. What happens without
   `extern "C"`?
2. **Lines.** Wrap `FILE` as in chapter 21 and add `bool read_line(pp::Text<80> &line)`.

[`solutions/ch22.cpp`](solutions/ch22.cpp) and [notes](solutions/22-using-c-libraries.md)

## Common mistakes

- Forgetting `extern "C"`.
- Giving a C library the address of a C++ member function. C can only call ordinary functions.

**In depth:** [background and reference for advanced readers](in-depth/22-using-c-libraries.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
