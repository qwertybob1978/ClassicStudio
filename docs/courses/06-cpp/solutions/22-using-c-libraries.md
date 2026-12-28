# Solutions for chapter 22

[Back to the chapter](../22-using-c-libraries.md)

The wrapper is in [`ch22.cpp`](ch22.cpp).

## 1. Two files

The header holds the `struct` and the declarations. Build with `gcc -c stack_c.c` and then
`g++ ch22.cpp stack_c.o`. Without `extern "C"` around the include, the linker cannot find the functions.

## 2. Lines

Read characters with `fgetc` until a new line or the end of the file, and `append` each one. Return `false` when the end
of the file comes before any character.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
