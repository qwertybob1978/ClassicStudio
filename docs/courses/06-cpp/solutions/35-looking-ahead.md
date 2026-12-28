# Solutions for chapter 35

[Back to the chapter](../35-looking-ahead.md)

The C++11 program is [`ch35_cpp11.cpp`](ch35_cpp11.cpp).

## 1. Newer model

Good first changes: `= delete`, `nullptr` and `auto`. Keep the public functions the same, so that the tests do not
change.

## 2. The cost

`std::function` and `std::vector` bring code and may take memory from the heap. Measure by building both versions and
comparing the sizes of the programs, and by counting calls of `new` in a test.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
