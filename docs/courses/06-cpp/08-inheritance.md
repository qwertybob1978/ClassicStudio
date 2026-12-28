# 8. Inheritance

## Goal

At the end you can tell "is a" from "has a", and choose between inheritance and a member.

## Words you need

- **Inheritance**: making a new class from an existing one. The new class gets everything the old one has.
- **Base class**: the class you start from. **Derived class**: the new class.
- **Slicing**: losing the extra part of a derived object when you copy it into a base object.

## Is a, and has a

A game has things on the screen. Each has a position. A ghost is one such thing, and it can also be frightened:

<!-- quote: docs/courses/06-cpp/solutions/ch08.cpp -->
```cpp
class Ghost : public Sprite
{
  public:
    Ghost(int x, int y) : Sprite(x, y), scared_(false)
```

`class Ghost : public Sprite` says: a `Ghost` **is a** `Sprite`. It has everything a `Sprite` has, and you can use it
wherever a `Sprite &` is wanted. In the initialiser list, `Sprite(x, y)` builds the base part first.

The same file also gives a `Sprite` a position as a member. A sprite **has a** position. It is not a kind of position.

```mermaid
classDiagram
    class Position {
        -int x_
        -int y_
        +move(dx, dy)
    }
    class Sprite {
        +position() Position
    }
    class Ghost {
        -bool scared_
        +scare()
        +points() int
    }
    Sprite <|-- Ghost : is a
    Sprite *-- Position : has a
```

The hollow triangle points to the base class. The filled diamond means that the position is part of the sprite and ends
with it.

## When to inherit

Why does this difference matter? Because inheritance is a promise: **everything that is true of the base class is also
true of the derived class**. Code written for a `Sprite` will be used with your `Ghost`, and it must still work. A member
makes no such promise; it is only a part.

So inherit only when the sentence "a ghost is a sprite" is true in every way. When you are not sure, use a member. You
can change a member without surprising anyone.

A classic trap: a square "is a" rectangle in mathematics. But if a `Rectangle` has `set_width`, code that uses it expects
the height to stay the same. A square cannot keep that promise.

## What an object looks like in memory

An object of a derived class is the base class's members, followed by its own. So `sizeof(Ghost)` is at least
`sizeof(Sprite)`. If you pass a `Ghost` **by value** to a function that wants a `Sprite`, only the `Sprite` part is
copied and the rest is cut off. This is **slicing**. Pass objects by reference, and it cannot happen.

## Names

Give the parts of your program names from one picture that everyone in the team knows: sprites and ghosts, windows and
buttons, a desk and its folders. Such a shared picture is called a **metaphor**, and it makes talking about the design
much easier.

## Testing: groups of inputs

Inputs that the program treats in the same way form an **equivalence class**. You do not need to test every number; test
one from each class. For `points()` there are two: a scared ghost and one that is not scared.

## Follow along

1. Run `python build.py 8`. You see `4 checks, 0 failed`.
2. Open `platforms/panelspp/include/pp/widget.hpp`. A `CheckBox` is a `Button`, and a `Button` is a `Widget`. Which
   promises of `Button` does `CheckBox` keep?

## Exercises

1. **Fruit.** Add `class Fruit : public Sprite` with `int points() const`. *Check:* `nudge` works on a fruit.
2. **The square.** Write `Rectangle` with `set_width` and `set_height`, and `Square` derived from it.
   *Check:* write the test that shows the trouble.

[Solutions](solutions/08-inheritance.md)

## Common mistakes

- Inheriting only to use some code. Use a member instead.
- A function in the derived class with the same name hides **all** functions of that name in the base class.
- Deep trees of classes. Two levels are usually enough.

**In depth:** [background and reference for advanced readers](in-depth/08-inheritance.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
