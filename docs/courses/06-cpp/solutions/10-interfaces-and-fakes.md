# Solutions for chapter 10

[Back to the chapter](../10-interfaces-and-fakes.md)

## 1. Remaining

```cpp
unsigned long remaining()
{
    if (!used_) return 0;
    const unsigned long passed = clock_.now() - last_;
    return passed >= wait_ ? 0 : wait_ - passed;
}
```

## 2. Dice

Make `class Dice` with a virtual destructor and `virtual int roll() = 0;`. The fake keeps a pointer to an array of
numbers and an index, and returns the next number on each call. A rule such as "a six lets you throw again" can now be
tested with the script 6, 2.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
