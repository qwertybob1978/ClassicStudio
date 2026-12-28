# Solutions for chapter 4

[Back to the chapter](../04-constructors-and-destructors.md)

## 1. Compare

```cpp
bool earlier_than(const TimeOfDay &other) const
{
    return hours_ * 60 + minutes_ < other.hours_ * 60 + other.minutes_;
}
```

At most 1439, so an `int` is enough. Equal times give `false`. An object may read the private members of another object
of the same class.

## 2. Order

The second object in the inner block begins after `inner` and ends **before** it.

## 3. A surprise

It declares a function `now` that takes nothing and returns a `TimeOfDay`. With the flags of the course, `g++` stops at
the declaration: the empty brackets were read as a function. Without `-Werror` you also get the message for
`now.hours()`, which says that `now` is not a class.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
