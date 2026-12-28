# 35. Looking ahead: C++11 and later, on the PC

## Goal

At the end you know what newer C++ would change, and why this course did without it.

## Explanation

| C++98, as here | C++11 and later |
|---|---|
| `delete` in destructors | `std::unique_ptr`: the owner deletes by itself |
| fixed `pp::List` | `std::vector` |
| explicit types | `auto` |
| `for (int i = 0; ...)` | `for (const auto &item : items)` |
| private copy constructor | `= delete` |
| `0` for no pointer | `nullptr` |
| `Signal` with slot classes | `std::function` and lambdas |

[`solutions/ch35_cpp11.cpp`](solutions/ch35_cpp11.cpp) is the tune of chapter 6 again: no destructor to write. It is
built with `-std=c++11` and does not build for DOS.

**Design lesson:** the ideas stay (ownership, interfaces, model and view); the typing gets shorter.

**Coding standard rule.** A project states its language version.

**Practice: keep learning,** one feature at a time, with a test.

**Testing:** the same tests must pass after the rewrite. That is what makes a rewrite safe.

## Follow along

Run `python build.py 35`. Then try `-std=c++98` on the same file and read the first messages.

## Exercises

1. Rewrite your model in C++11 on a copy. *Check:* the tests are unchanged and pass.
2. Name one thing from the list that would cost too much memory on an 8088, and measure it.

## Solutions

[`solutions/ch35_cpp11.cpp`](solutions/ch35_cpp11.cpp).
