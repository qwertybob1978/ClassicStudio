# 1. Your first C++ program

## Goal

At the end you have built and run a C++ program with no warnings, and you know the first differences from C.

## Words you need

- **Source code**: the text of your program, written by you.
- **Compiler**: the program that turns source code into a program that the computer can run. For C++ on your PC you
  use `g++`. For MS-DOS you use `wpp`, which is part of Open Watcom.
- **Warning**: a message from the compiler that says "this is allowed, but perhaps it is not what you mean".
- **Namespace**: a named box for functions and other things, so that two parts of a program can use the same name.

## What is C++?

C++ grew out of C. Almost every C program is also a C++ program, so everything you learnt in
[course 1](../01-c/README.md) is still useful. You do not start again. C++ adds tools for writing larger programs: you
can put data and the functions that use it together (chapter 3), and you can write parts that other parts can use
without knowing what is inside (chapters 8 to 10).

In this course we use **C++98**, the version of C++ from the year 1998. Why such an old one? Because our programs must
run on old computers. Open Watcom, the compiler for MS-DOS, understands C++98 well, so the same code runs on a PC from
1981 and on your new one. We also leave out some parts of C++ (exceptions and the standard library), because they cost
too much memory on a small machine. Chapter 35 shows what newer C++ offers.

## The program

C++ source files end in `.cpp`. Header files end in `.hpp`. Here is a small program:

<!-- program: ch01/hello.cpp -->
```cpp
#include <stdio.h>

namespace
{

const int PENCE_PER_POUND = 100;

int pence(int pounds, int rest)
{
    return pounds * PENCE_PER_POUND + rest;
}

} // namespace

int main()
{
    for (int i = 0; i < 3; ++i) {
        printf("line %d\n", i + 1);
    }
    printf("%d pence\n", pence(2, 5));
    return 0;
}
```

<!-- output: ch01 -->
```text
line 1
line 2
line 3
205 pence
```

You can read most of it already. Let us look at what is different from C.

**`const int` instead of `#define`.** In C you often write `#define PENCE_PER_POUND 100`. The line `const int
PENCE_PER_POUND = 100;` does the same job, but now the name has a type, and the compiler knows where it may be used.
When you make a mistake, the message names your constant instead of a bare number.

**`namespace { ... }` instead of `static`.** Everything between these brackets belongs to this file only. Other files
cannot see `pence`, so they cannot clash with it. In C you write `static` before each function for the same reason.

**`for (int i = 0; ...)`.** You declare a variable where you first need it. Here `i` exists only inside the loop. This
is good: a variable that lives for a short time cannot be changed by mistake far away.

**`int main()`.** In C++ empty brackets mean "no parameters". You do not need to write `void`.

## Warnings are your first test

A compiler warning costs you nothing to fix today. The same mistake can cost you hours when the program is large. So we
switch on many warnings and treat each warning as an error:

```
g++ -std=c++98 -Wall -Wextra -Werror -pedantic ch01.cpp -o ch01
```

- `-std=c++98`: use the C++ of 1998.
- `-Wall -Wextra`: show many warnings.
- `-Werror`: stop at a warning, so you cannot ignore it.
- `-pedantic`: do not accept the compiler's own extras. Your code is then much more likely to work with other
  compilers.
- `-o ch01`: give the program the name `ch01`.

## Why design, and why one style?

A program of 50 lines needs no plan: you can hold all of it in your head. A program of 5000 lines that several people
change needs rules about which part knows what. Making those rules is called **design**, and every chapter of this
course teaches one step of it.

A team also agrees on one way of writing code: four spaces, at most 100 columns, braces on every block. It sounds
small. But when all code looks the same, you read what it does instead of how it is written. Our rules are in the
[C++ coding standard](../../cpp-coding-standard.md), and the file `.clang-format` in the repository can format your
code for you.

## Follow along

1. Open a terminal in the folder `docs/courses/06-cpp/solutions`.
2. Build and run the program of this chapter's tests:

   ```
   g++ -std=c++98 -Wall -Wextra -Werror -pedantic ch01.cpp -o ch01
   ./ch01
   ```

3. You see three lines and `2 checks, 0 failed`. The lines that start with `CHECK` in [`ch01.cpp`](solutions/ch01.cpp)
   are small tests. Chapter 3 explains how they work.
4. Change `i < 3` to `i < 5`, build again and run. You now see five lines.

The script `python build.py 1` does the same build for you.

## Exercises

1. **Pounds.** Add a function `int pounds(int pence)` that gives the number of whole pounds.
   *Check:* `CHECK_EQ(pounds(205), 2);` passes.
2. **An unused variable.** Declare `int spare = 1;` inside `main` and do not use it. Build.
   *Check:* the build fails, and the message names `spare`.
3. **The DOS compiler.** Build the file with `wpp -wx -we -zq ch01.cpp`.
   *Check:* it finishes without a message.

[Solutions](solutions/01-first-program.md)

## Common mistakes

- `g++: command not found`: install MinGW, and put its `bin` folder on your PATH.
- Silencing a warning without reading it. Read it first; it is usually right.
- Forgetting `-std=c++98`, and then using something that does not exist on MS-DOS.

**In depth:** [background and reference for advanced readers](in-depth/01-first-program.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
