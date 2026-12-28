# Solutions for chapter 8

[Back to the chapter](../08-inheritance.md)

## 1. Fruit

Derive `Fruit` from `Sprite`, give it a constructor that passes `x` and `y` to `Sprite`, and `int points() const` that
returns 100. `nudge` takes a `Sprite &`, so a `Fruit` is accepted.

## 2. The square

The test: make a `Square` of side 2, use it as a `Rectangle &`, call `set_width(5)`, and check that the height is still
2. A square that stays square fails this check. So a square should not be derived from a rectangle that can change.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
