# 35. Looking ahead: C++11 and later, on the PC

## Goal

At the end you know what newer C++ would change, and why this course did without it.

## Words you need

- **Standard**: the official description of the language. C++98, C++11 and later are versions of it.
- **Standard library**: the ready made classes that come with a compiler.

## Why C++98 here?

Open Watcom, our compiler for DOS, is strong in C++98 but supports little of the newer versions. And parts of the
standard library are large for a machine with little memory. So this course teaches what works on every target. The
ideas you learnt do not get old.

## What changes

| C++98, as here | C++11 and later |
|---|---|
| `delete` in destructors | `std::unique_ptr`: the owner deletes by itself |
| a fixed `pp::List` | `std::vector`, which grows |
| writing every type | `auto` lets the compiler work it out |
| `for (int i = 0; ...)` | `for (const auto &item : items)` |
| a private copy constructor | `= delete` |
| `0` for "no object" | `nullptr` |
| `Signal` with slot classes | `std::function` and lambdas, functions written where they are used |

[`solutions/ch35_cpp11.cpp`](solutions/ch35_cpp11.cpp) is the tune of chapter 6 again, with no destructor to write:

<!-- quote: docs/courses/06-cpp/solutions/ch35_cpp11.cpp -->
```cpp
    std::vector<std::unique_ptr<Note>> notes_; // owns: no destructor to write, no copying
```

The one line says what chapter 6 needed several functions for: the tune owns its notes.

```mermaid
classDiagram
    class Tune {
        +add(pitch)
        +clear()
        +pitches() long
    }
    class Note {
        +int pitch
    }
    Tune *-- Note : owns
```

It is built with `-std=c++11` and does not build for DOS. A project should say which version it uses, in its build file,
so that nobody has to guess.

## A safe way to change

To move code to a newer version, change one kind of thing at a time, and run the same tests after each step. The tests
do not change. That is what makes it safe.

## Follow along

1. Run `python build.py 35`. You see `3 checks, 0 failed`.
2. Build the same file with `-std=c++98` and read the first messages. Which line is the first to fail?

## Exercises

1. **Newer model.** Rewrite your model in C++11, in a copy. *Check:* the tests are unchanged and pass.
2. **The cost.** Name one thing from the table that might cost too much memory on an 8088, and say how you would measure
   it.

[`solutions/ch35_cpp11.cpp`](solutions/ch35_cpp11.cpp) and [notes](solutions/35-looking-ahead.md)

## Common mistakes

- Using a newer feature "just once" in a program that must also build for DOS.

**In depth:** [background and reference for advanced readers](in-depth/35-looking-ahead.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
