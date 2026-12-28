# 1. The first C++ program: what changes from C

## Goal

At the end you have built a C++ program with no warnings, and you know the first differences from C.

## Words you need

- **Compiler**: the program that turns source code into a program that runs. For C++ on the PC you use `g++`; for
  MS-DOS, `wpp` from Open Watcom.
- **Warning**: the compiler's way of saying "this is allowed, but probably not what you mean".

## Explanation

C++ grew out of C. Most C is also C++, so what you learnt in [course 1](../01-c/README.md) still holds. These are the
first differences you meet:

| In C | In C++98 |
|---|---|
| `#define LIMIT 10` | `const int LIMIT = 10;`: it has a type and a scope |
| variables often declared at the top | declare a variable where you first need it, also in `for (int i = 0; ...)` |
| `static` for a file's private things | `namespace { ... }` |
| one name, one function | the same name for different parameter types (chapter 2) |
| `struct` holds data | a `class` holds data and the functions that work on it (chapter 3) |

The files end in `.cpp` and headers in `.hpp`.

**C++98.** This course uses the C++ of 1998. Open Watcom understands it, so the same code runs on an 8088. We use no
exceptions, no run time type information and no standard library.

**Design lesson: why design?** A program of 50 lines needs none. A program of 5000 lines that several people change
needs rules about which part knows what. That is design. This course teaches one step of it in every chapter.

**Coding standard rule.** Four spaces, at most 100 columns, braces on every block. The rest is in the
[C++ coding standard](../../cpp-coding-standard.md). The file `.clang-format` in the repository formats for you.

**Practice: a coding standard** (from Extreme Programming). The team agrees on one style, so that nobody can see who
wrote a line, and nobody argues about braces.

**Testing: build with no warnings.** The cheapest test is the compiler. Switch the warnings on and treat them as errors.

## Follow along

1. Open [`solutions/ch01.cpp`](solutions/ch01.cpp).
2. In a terminal in `solutions/`, build and run it:

   ```
   g++ -std=c++98 -Wall -Wextra -Werror -pedantic ch01.cpp -o ch01
   ./ch01
   ```

3. You see three lines and `2 checks, 0 failed`. The `CHECK` lines are tests; chapter 3 explains them.
4. Change `< 3` to `< 5`, build again, and run.

`python build.py 1` does the same build for you.

## Exercises

1. Add a function `pounds(int pence)` that gives the whole pounds. *Check:* `CHECK_EQ(pounds(205), 2)` passes.
2. Declare a variable that you never use, and build. *Check:* the build fails and the message names the variable.
3. Build the same file for MS-DOS with `wpp -wx -we -zq ch01.cpp` (Open Watcom). *Check:* what differs?

## What can go wrong

- `g++: command not found`: install MinGW and put its `bin` folder on the PATH.
- "comparison between signed and unsigned": two numbers of different kinds are compared. Make them the same type; do
  not silence the warning.
