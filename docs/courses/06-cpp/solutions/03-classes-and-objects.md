# Solutions for chapter 3

[Back to the chapter](../03-classes-and-objects.md)

## 1. Undo

The test and `undo()` are in [`ch03.cpp`](ch03.cpp). The test presses twice, undoes once and checks for 1, then undoes
twice and checks for 0.

## 2. At the limit

```cpp
bool at_limit() const
{
    return value_ == limit_;
}
```

Test a new counter (`false`), then press 999 times (`true`).

## 3. Private means private

The message says that `value_` is private within this context. The compiler protects your rule for you.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
