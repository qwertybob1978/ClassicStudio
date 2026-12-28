# 9. Virtual functions

## Goal

At the end you can call one function on many kinds of object, and each object does it in its own way.

## Words you need

- **Virtual function**: a function that a derived class may replace, and that is chosen by the object at run time.
- **Override**: to write your own version of a virtual function in a derived class.
- **Pure virtual function**: a virtual function with no body in the base class, written `= 0`.
- **Polymorphism**: "many forms": one call, different behaviour.

## The problem

In C, a program that handles boxes and triangles usually stores a type number in a `struct` and writes a `switch`:
"if it is a box, do this; if it is a triangle, do that". Then the same `switch` appears in the drawing code, the saving
code and the counting code. When you add a circle, you must find every one of them.

## The solution

<!-- quote: docs/courses/06-cpp/solutions/ch09.cpp -->
```cpp
class Shape
{
  public:
    virtual ~Shape()
    {
    }
    virtual long area() const = 0;
```

`Shape` says what every shape can do: it can give its area. `= 0` means `Shape` cannot say how, so you cannot make a
plain `Shape`; each derived class must write `area()`. `Box` and `Triangle` do.

<!-- quote: docs/courses/06-cpp/solutions/ch09.cpp -->
```cpp
long total_area(const Shape *const *shapes, int count)
{
    long total = 0;
    for (int i = 0; i < count; ++i) total += shapes[i]->area();
    return total;
}
```

`total_area` does not know which shapes exist. It asks each one. **A new shape needs no change here.** That is why this
is worth learning: you add code without touching code that already works.

## What happens at the call

Without the word `virtual`, the type of the **pointer** decides which function runs. With `virtual`, the type of the
**object** decides:

```mermaid
sequenceDiagram
    participant total_area
    participant b as Box
    participant t as Triangle
    total_area->>b: area()
    b-->>total_area: 60000
    total_area->>t: area()
    t-->>total_area: 25
```

## What it costs

The compiler makes one table of function addresses for each class with virtual functions, called the **vtable**. Each
object holds one pointer to its class's table. On MS-DOS that pointer is 2 or 4 bytes, on the Amiga 4. A virtual call
looks up the address and then jumps. This is cheap, but do not do it once for every pixel of a picture.

## The virtual destructor

Look at `virtual ~Shape()`. If you delete a `Box` through a `Shape *` and the destructor is not virtual, only the
`Shape` part is cleaned up. So our rule: **a class that is deleted through a base pointer has a virtual destructor.**

## Changing old code safely

Turning a `switch` into classes is a refactoring (chapter 5). Do it for one kind at a time, and run the tests after each.

## Testing: substitution

What is true of a `Shape` must be true of every shape. So run the same checks on each derived class.

## Follow along

1. Run `python build.py 9`. You see `3 checks, 0 failed`.
2. Remove the word `virtual` from `name()` in `Shape` and run. Which check fails, and why? Put it back.

## Exercises

1. **Circle.** Add a `Circle`; use `355 / 113` for pi, with `long`. *Check:* add it to the array; `total_area` does not
   change.
2. **The largest.** Write `int largest(const Shape *const *shapes, int count)`, which gives the index of the largest.

[Solutions](solutions/09-virtual-functions.md)

## Common mistakes

- A missing `const` in the derived function. Then it is a **different** function, and the base class's version is called.
  Copy the declaration exactly.
- Calling a virtual function from a constructor. The base class's version runs, because the derived part does not exist
  yet.

**In depth:** [background and reference for advanced readers](in-depth/09-virtual-functions.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
