# 5. const and information hiding: in depth

[Back to the chapter](../05-const-and-information-hiding.md)

Welcome! Deciding what a class shows is design work, and you have already started doing it. This page gives you a few
more ideas to think with, from hiding decisions to hiding code.

## Invariants

A **class invariant** is a statement that is true of every object between calls of its public functions, for example
"`0 <= value_ <= limit_`". The constructor establishes it and each member function preserves it. Private data is what
makes this guarantee possible: only the class's own code can break it.

## Getters and setters in proportion

A getter and setter for every member expose the representation as surely as public data would. Offer operations in the
language of the problem (`damage(amount)`, not `set_health(health() - amount)`), and provide a setter only where it can
check something.

## Information hiding

David Parnas's paper "On the criteria to be used in decomposing systems into modules" (1972) argued that each module
should hide a design decision that is likely to change. A class that hides how it stores its items can change from an
array to a list without touching its users.

## Physical hiding

Private members are still *visible* in the header, so changing them forces dependents to be recompiled. The **pimpl**
idiom hides them behind a pointer:

```cpp
class Window
{
  public:
    Window();
    ~Window();
  private:
    class Impl;   // defined in the .cpp file
    Impl *impl_;
};
```

It costs a heap allocation and an extra indirection, which matter on a small machine, and it requires the copy operations
to be written or forbidden.

## `friend`

A `friend` may see private members. It extends the class's own boundary, and is reasonable for a closely bound helper,
such as `pp::Window` being a friend of `pp::Widget` in PanelsPP.

## `const` as design

A function that takes `const Model &` states that it only reads. `const` spreads: once one function is `const`, those it
calls must be too. Introduce it early, since adding it late forces many changes at once.

## Your next step

Look at one of your classes and name the decision it hides. If you cannot name one, that is a good place to improve.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
