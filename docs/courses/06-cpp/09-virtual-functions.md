# 9. Virtual functions

## Goal

At the end you can call one function on many kinds of object and get each one's own behaviour.

## Explanation

Without `virtual`, the type of the **pointer** decides which function runs. With `virtual`, the type of the **object**
decides:

```cpp
const Shape *shapes[2] = {&box, &triangle};
shapes[0]->area();   // Box::area
```

`= 0` makes a function **pure**: the class cannot be made into an object, and derived classes must write it.

**Design lesson: polymorphism.** `total_area` does not know which shapes exist. A new shape needs no change in it. That
replaces the `switch` on a type number that C programs grow.

**Memory: vtables.** Each class with virtual functions has one table of function addresses; each object holds one
pointer to it. That is 2 or 4 bytes per object on DOS and 4 on the Amiga, and a call goes through two addresses.
Cheap, but not for every pixel of a picture.

**Coding standard rule.** A class that is deleted through a base pointer has a virtual destructor.

**Practice: refactoring.** Turn a `switch` on a kind into classes, one kind at a time, tests green after each.

**Testing: substitution.** Run the same checks on each derived class: whatever is true of a `Shape` must be true of
all.

## Follow along

Run `python build.py 9`. Remove `virtual` from `Shape::name` and see which check fails.

## Exercises

1. Add a `Circle` (use 355 / 113 for pi with `long`). *Check:* add it to the array; `total_area` is unchanged.
2. Write `int largest(const Shape *const *shapes, int count)`, the index of the largest.

## Solutions

[`solutions/ch09.cpp`](solutions/ch09.cpp).

## What can go wrong

- A missing `const` in the derived function makes a different function: the base's is called. Copy the declaration.
- Calling a virtual function from a constructor calls the base's version.
