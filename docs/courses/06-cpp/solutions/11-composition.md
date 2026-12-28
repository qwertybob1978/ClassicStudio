# Solutions for chapter 11

[Back to the chapter](../11-composition.md)

## 1. Count

Add `virtual int count() const = 0;` to `Entry`. A `File` returns 1. A `Folder` adds the counts of its children, so an
empty folder gives 0.

## 2. Itself

In `add`, write `if (entry == 0 || entry == this) return;`. This does not stop a longer loop (a folder inside its own
child); for that, each entry would need to know its parent.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
