# 4. Constructors and destructors

## Goal

At the end you can make sure that an object is correct from the first moment it exists, and you know when it ends.

## Words you need

- **Constructor**: a function that runs when an object is made. It has the name of the class.
- **Destructor**: a function that runs when an object ends. Its name is `~` and the name of the class.
- **Invariant**: something that is true about an object during its whole life.
- **Lifetime**: the time from the making of an object to its end.

## The constructor

In C you can declare a `struct` and forget to fill it in. It then holds whatever was in that memory before. A
**constructor** makes this impossible: it runs by itself, every time an object is made.

<!-- quote: docs/courses/06-cpp/solutions/ch04.cpp -->
```cpp
    TimeOfDay(int hours, int minutes) : hours_(0), minutes_(0)
    {
        add_minutes(hours * 60L + minutes);
    }
```

The part after the colon is the **initialiser list**. It gives each member its first value, before the body runs. Write
the members in the same order as in the class, because C++ initialises them in that order, whatever you write.

Then the body calls `add_minutes`, which puts the time into the right range. So `TimeOfDay(25, 70)` becomes 2:10.

## Invariants

A time of day has a rule: the hours are from 0 to 23 and the minutes from 0 to 59. This rule is an **invariant**. The
constructor makes it true, and every function that changes the object keeps it true.

Why is this so useful? All the other code can **trust** the object. A function that prints a time never has to ask "what
if the minutes are 75?". That question is answered in one place. When you design a class, ask first: what must always be
true? Then make sure that no function can leave the object in another state.

Notice the `60L`. The `L` makes the number a `long`. On a 16-bit machine an `int` can hold at most 32767. The minutes of
one day (1440) fit, but larger sums may not, and then the result is silently wrong.

## The destructor and lifetime

<!-- program: ch04/life.cpp -->
```cpp
#include <stdio.h>

namespace
{

class Section
{
  public:
    explicit Section(const char *name) : name_(name)
    {
        printf("begin %s\n", name_);
    }
    ~Section()
    {
        printf("end %s\n", name_);
    }

  private:
    const char *name_;
};

} // namespace

int main()
{
    Section outer("outer");
    {
        Section inner("inner");
    }
    printf("still here\n");
    return 0;
}
```

<!-- output: ch04 -->
```text
begin outer
begin inner
end inner
still here
end outer
```

You did not call the destructor anywhere. C++ calls it when the block in which the object was made ends. The diagram
shows the order: `main` causes each object to be made, and each block ends its own objects.

```mermaid
sequenceDiagram
    participant main
    participant outer
    participant inner
    main->>outer: constructor
    main->>inner: constructor
    main->>inner: destructor at the end of the inner block
    main->>outer: destructor at the end of main
```

Objects end in the opposite order of their making. Chapter 7 uses this to give back files and locks safely, without you
having to remember it.

The word `explicit` before the constructor says: "do not turn a `const char *` into a `Section` by yourself". Without
it, C++ may convert values in places where you did not expect it. We write `explicit` before every constructor with one
parameter.

**No global objects with constructors.** An object declared outside all functions would be made before `main` runs. On
our small machines you cannot be sure in which order that happens, or that it happens at all. So we do not do it.

## Test first

In this chapter you learn a habit that changes how you write code. It is called **test-driven development**:

1. **Red.** Write a test for something your code cannot do yet. Run it and see it fail.
2. **Green.** Write the least code that makes the test pass.
3. **Tidy.** Make the code clean. The test tells you that you broke nothing.

Why write the test first? You must decide what the code should do before you think about how. And you have seen the test
fail, so you know that it can fail.

## Follow along

1. Run `python build.py 4`. You see `9 checks, 0 failed`.
2. Try the cycle: in a copy of the file, make the body of `add_minutes` empty. Run and read the failures.
3. Write the body again until all checks pass.

## Exercises

1. **Compare.** Add `bool earlier_than(const TimeOfDay &other) const`.
   *Check:* test a time that is earlier, one that is later and one that is equal.
2. **Order.** In the program above, add a second object after `inner` in the same inner block. Write down the output you
   expect, then run it. *Check:* your list is the same.
3. **A surprise.** What does `TimeOfDay now();` mean? *Check:* call `now.hours()` and read the message.

[Solutions](solutions/04-constructors-and-destructors.md)

## Common mistakes

- `TimeOfDay now();` declares a **function**, not an object.
- Forgetting a member in the initialiser list. It then holds rubbish until you give it a value.
- Using `int` for a sum that can pass 32767.

**In depth:** [background and reference for advanced readers](in-depth/04-constructors-and-destructors.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
