# Solutions for chapter 14

[Back to the chapter](../14-state-and-strategy.md)

## 1. Broken

Arrows: from `Locked` and from `Open` to `Broken` on a new event such as `KICK`, and from `Broken` to `Locked` on
`REPAIR`. In `Broken`, coins and pushes change nothing. Test each of these squares.

## 2. Children

`price` returns `base < 100 ? 0 : base`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
