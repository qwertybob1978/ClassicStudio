# 3. Classes and objects

## Goal

At the end you can say how a class differs from a struct, write a class that keeps its data to itself, make objects from
it and test them.

## Words you need

- **Class**: the description of a kind of thing: the data it has and the things it can do.
- **Object**: one thing made from that description. A class `Counter` can have many objects.
- **Member**: data or a function inside a class.
- **Public** and **private**: what code outside the class may use, and what only the class itself may use.
- **Unit test**: a test of one small part, such as one class, on its own.

## Why classes?

In C you write a `struct` for the data, and functions somewhere else that change it. Nothing stops any line of the
program from changing the data directly. Suppose a counter must never go above 999. In C, every place that changes the
number must remember that rule. One forgotten place is a bug, and you may search for it for a long time.

A **class** puts the data and the functions together, and decides what the outside may touch:

<!-- quote: docs/courses/06-cpp/solutions/ch03.cpp -->
```cpp
class Counter
{
  public:
    Counter() : value_(0), limit_(999)
    {
    }
    int value() const
    {
        return value_;
    }
    void press()
    {
        if (value_ < limit_) ++value_;
    }
```

Read it from the top:

- `public:` starts the part that everyone may use.
- `Counter() : value_(0), limit_(999)` runs when an object is made. Chapter 4 explains it.
- `int value() const` gives the number back. The word `const` after the brackets promises that this function does not
  change the object.
- `press()` adds one, but only below the limit.
- Lower in the file, after `private:`, are `value_` and `limit_`. Only the functions of `Counter` can touch them.

## Struct and class side by side

The picture shows the C way on the left and the class on the right. In the picture, `+` means public and `-` means
private.

```mermaid
classDiagram
    class CounterData {
        +int value
        +int limit
    }
    class Counter {
        -int value_
        -int limit_
        +value() int
        +press()
        +reset()
    }
```

The `struct` has only data, and all of it is open. The class hides its data and offers functions. In C++ the words
`struct` and `class` are almost the same thing: in a `struct` everything is public until you say otherwise, and in a
`class` everything is private until you say otherwise. We use `struct` for a plain bundle of values, and `class` for a
thing with rules.

## Encapsulation

Because nothing outside the class can set `value_`, the rule "never above 999" is written **once**, in `press()`, and
nobody can break it. Keeping data inside and offering functions is called **encapsulation**. It is the first and most
important idea of object-oriented design. When a number is wrong, you know that only a few functions can be the cause.

## Objects on the stack

```cpp
Counter counter;
counter.press();
```

This makes an object. You do not ask for memory yourself and you do not give it back. The object lives until the end of
the block it is declared in. Its size is only the size of its data: the functions exist once in the program, however
many counters you make. So a class costs no more memory than a `struct`, which matters on a machine with 640 KB.

## Write only what you need

`Counter` has no function to set the value to any number. Nobody asked for one. **Simple design** means: write what
today's need and today's test ask for. Code you write "for later" must still be read, tested and repaired, and often
"later" never comes.

## Your first test framework

A test checks your code for you, every time, much faster than you can. Ours is the small file
[`solutions/cpptest.hpp`](solutions/cpptest.hpp). Read it. It counts the checks and the failures, and it gives you
three words:

- `CHECK(condition)`: the condition must be true.
- `CHECK_EQ(actual, expected)`: two numbers must be equal. When they are not, you see both.
- `CHECK_TEXT(actual, expected)`: two texts must be equal.

These are **macros**, not functions. Why? Only a macro knows the file and the line where you wrote it, and only a macro
can turn your condition into text to print. That is why a failure tells you exactly where to look.

Each test is a function with a name that reads like a sentence, such as `stops_at_999`. When it fails, the name already
says what is broken.

## Follow along

1. Read [`solutions/ch03.cpp`](solutions/ch03.cpp).
2. Run `python build.py 3`. You see `5 checks, 0 failed`.
3. Change the limit from 999 to 99 and run again. Read which check failed, on which line, and the two numbers. Then put
   999 back.

## Exercises

1. **Undo.** Before you look at `undo()` in the file, write the test `counts_and_goes_back` yourself. Then write
   `undo()`, which goes back by one but never below zero. *Check:* your test passes.
2. **At the limit.** Add `bool at_limit() const`. *Check:* one test where it is `false` and one where it is `true`.
3. **Private means private.** Write `counter.value_ = 5;` in a test. *Check:* the compiler refuses. Read its message.

[Solutions](solutions/03-classes-and-objects.md)

## Common mistakes

- Forgetting the semicolon after the closing brace of a class. The compiler then complains about the **next** line.
- A function that only reads but is not marked `const`. You cannot call it through a `const` reference.
- Making everything `public`. Then the class protects nothing.

**In depth:** [background and reference for advanced readers](in-depth/03-classes-and-objects.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
