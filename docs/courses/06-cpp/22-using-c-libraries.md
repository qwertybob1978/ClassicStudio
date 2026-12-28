# 22. Using a C library from C++

## Goal

At the end you can call C code and give it a safe C++ face.

## Explanation

A C++ compiler encodes parameter types into function names (so overloading works). A C function has its plain name. So
the header of a C library is included inside `extern "C" { ... }`.

The spreadsheet examples use the C engine `sheet.c` unchanged; only the screen is C++
(`platforms/cpp/apps/spreadsheet`). The Tune Deck example does the same with the music engine.

**Design lesson: wrap, do not rewrite.** Tested C code stays. A small class owns its handle, checks the arguments and
releases it.

**Coding standard rule.** A class that owns a C handle cannot be copied.

**Practice: collective ownership of the old code too.** Read it before you wrap it.

**Testing: test through the wrapper.** The test describes what your program needs from the library.

## Follow along

Run `python build.py 22`. In the real layout the three C functions are in a `.c` file, built with `gcc`, and linked
with `g++`.

## Exercises

1. Move the C functions into `stack_c.c` and `stack_c.h` and build both ways. What happens without `extern "C"`?
2. Wrap `FILE` as in chapter 21 and add `bool read_line(pp::Text<80> &)`.

## Solutions

[`solutions/ch22.cpp`](solutions/ch22.cpp).

## What can go wrong

- "undefined reference to stack_c_new(int)": the `extern "C"` is missing.
