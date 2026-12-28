# Solutions for chapter 29

[Back to the chapter](../29-memory-faults.md)

The repaired program is [`ch29.cpp`](ch29.cpp).

## 1. Sanitiser

In WSL, from the folder of your tests: `g++ -std=c++98 -g -fsanitize=address,undefined test.cpp -o test && ./test`.
A report names the line of the wrong access and the line where the memory was taken.

## 2. Stack mark

Make the array `volatile`, so that the compiler does not remove the writes. Count from one end how many bytes are still
`0xAA`. On which end to start depends on the direction in which the stack grows.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
