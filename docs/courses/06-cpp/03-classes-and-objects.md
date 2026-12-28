# 3. Classes and objects

## Goal

At the end you can write a class that keeps its data to itself, and test it.

## Words you need

- **Class**: the description of a kind of thing: its data and its functions.
- **Object**: one thing made from that description.
- **Member**: data or a function inside a class.

## Explanation

In C, a `struct` holds data and functions elsewhere change it. Anything can change it. A class puts both together and
decides what the outside may do:

```cpp
class Counter
{
  public:
    int value() const { return value_; }
    void press();
  private:
    int value_;
};
```

Only `Counter`'s functions can touch `value_`. A `const` after a function's name promises that it changes nothing.

**Design lesson: encapsulation.** The rule "never above 999" is written once, in `press()`. Because nothing else can
set `value_`, the rule cannot be broken.

**Memory: objects on the stack.** `Counter counter;` needs no `new`. The object lives until the end of its block, and
its size is the size of its data: functions cost no memory per object.

**Coding standard rule.** Classes are PascalCase, functions lower_snake_case, data members end in `_`.

**Practice: simple design.** Write what today's test needs. `Counter` has no "set value" because nobody asks for it.

**Testing: unit tests.** A unit test checks one class on its own. The course's framework is
[`solutions/cpptest.hpp`](solutions/cpptest.hpp): a counter of checks, a counter of failures, and three macros. Read
it. It is a macro, not a function, because only a macro knows the file and line of the check, and only a macro can
print the condition as text (`#condition`).

## Follow along

1. Read [`solutions/ch03.cpp`](solutions/ch03.cpp): each test is a function with a sentence for a name.
2. Run `python build.py 3`.
3. Change the limit to 99 and run. Read which check failed and on which line.

## Exercises

1. Write the test `counts_and_goes_back` before you look at it, then add `undo()`. *Check:* the test passes.
2. Add `bool at_limit() const`. *Check:* one test for false and one for true.
3. Try to write `counter.value_ = 5;` in a test. *Check:* the compiler refuses.

## What can go wrong

- A forgotten semicolon after the closing brace of a class gives confusing messages on the next line.
- A function that could be `const` but is not cannot be called through a `const` reference.
