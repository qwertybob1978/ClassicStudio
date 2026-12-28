# Solutions for chapter 21

[Back to the chapter](../21-files-and-errors.md)

The tested functions are in [`ch21.cpp`](ch21.cpp).

## 1. Safe saving

Save to `score.tmp`. Only when that returns `OK`, remove the old file and `rename` the new one. On DOS, `rename` fails
when the target exists, so the remove is needed.

## 2. Messages

A `switch` over `Result` with one `return` for each value, and no `default`, so that the compiler warns you when you add
a value and forget its message.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
