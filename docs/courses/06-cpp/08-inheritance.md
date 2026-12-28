# 8. Inheritance

## Goal

At the end you can tell "is a" from "has a" and choose between inheritance and a member.

## Explanation

`class Ghost : public Sprite` makes a `Ghost` that has everything a `Sprite` has, and can be used wherever a `Sprite&`
is wanted. The `Sprite` part is built first, by its own constructor, named in the initialiser list.

**Design lesson: is-a and has-a.** A ghost *is a* sprite. A sprite *has a* position: that is a member, not a base
class. Inherit only when every promise of the base class holds for the new one. When in doubt, use a member.

**Memory: object layout.** An object of a derived class is the base's members followed by its own. `sizeof(Ghost)` is
at least `sizeof(Sprite)`. Passing a `Ghost` **by value** as a `Sprite` cuts the extra part off (**slicing**), so pass
references.

**Coding standard rule.** Public inheritance only for is-a.

**Practice: metaphor.** Give the parts of the program names from one picture that everybody shares: sprites and ghosts,
windows and buttons, a desk and its folders.

**Testing: equivalence classes.** Inputs that behave alike form a class; test one of each. For `points()`: scared, and
not scared.

## Follow along

Run `python build.py 8`. Then look at `platforms/panelspp/include/pp/widget.hpp`: a `CheckBox` is a `Button`, which is
a `Widget`. Which promises does `Button` make that `CheckBox` keeps?

## Exercises

1. Add `class Fruit : public Sprite` with `int points() const`. *Check:* `nudge` works on it.
2. A `Square` derived from a `Rectangle` with `set_width`: write the test that shows the trouble.

## Solutions

[`solutions/ch08.cpp`](solutions/ch08.cpp).

## What can go wrong

- A function in the derived class with the same name hides all overloads of the base.
- Deep trees. Two levels are usually enough.
