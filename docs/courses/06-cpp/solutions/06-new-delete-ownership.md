# Solutions for chapter 6

[Back to the chapter](../06-new-delete-ownership.md)

## 1. Remove the first note

```cpp
bool remove_first()
{
    if (first_ == 0) return false;
    Note *next = first_->next;
    delete first_;
    first_ = next;
    if (first_ == 0) last_ = 0;
    --length_;
    return true;
}
```

Do not forget `last_`: without that line it points at a deleted note, and the next `add` writes into freed memory.

## 2. Lost

`delete` needs the address of the object. The address was never stored, so nobody can give it to `delete`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
