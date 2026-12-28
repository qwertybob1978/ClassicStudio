# Solutions for chapter 13

[Back to the chapter](../13-events.md)

## 1. Only once

At the start of `connect`:

```cpp
for (int i = 0; i < count_; ++i) {
    if (listeners_[i] == &listener) return false;
}
```

## 2. Leaving during a call

`disconnect` moves the later listeners one place down while the loop in `add` is running, so the next listener is
skipped. The test: connect three recorders where the first disconnects itself when called, and check that all three
letters appear. One way to repair it: loop over a copy of the list.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
