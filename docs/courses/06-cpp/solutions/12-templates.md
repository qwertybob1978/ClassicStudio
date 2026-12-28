# Solutions for chapter 12

[Back to the chapter](../12-templates.md)

## 1. Clear and contains

```cpp
void clear()
{
    next_ = 0;
    count_ = 0;
}
bool contains(const T &value) const
{
    for (int age = 0; age < count_; ++age) {
        if (newest(age) == value) return true;
    }
    return false;
}
```

## 2. Stack

Keep `T items_[Size]` and `int count_`. `push` returns `false` when `count_ == Size`; `pop(T &value)` returns `false`
when `count_ == 0`; `empty` returns `count_ == 0`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
