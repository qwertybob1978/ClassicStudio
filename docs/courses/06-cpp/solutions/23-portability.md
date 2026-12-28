# Solutions for chapter 23

[Back to the chapter](../23-portability.md)

The byte functions are in [`ch23.cpp`](ch23.cpp).

## 1. Too small

Look at scores, times in milliseconds, sizes of files and results of multiplications. `200 * 200` does not fit in a
16-bit `int`.

## 2. Same file

Write four bytes with `put_u32` and `fwrite`; read four bytes with `fread`, check that four arrived, then use `get_u32`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
