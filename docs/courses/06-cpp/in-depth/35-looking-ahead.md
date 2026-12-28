# 35. C++11 and later: in depth

[Back to the chapter](../35-looking-ahead.md)

Welcome! C++ did not stop in 1998. Here you can see what came later, so that you feel at home when you meet modern code
on your PC.

## The revisions

You do not need to learn these now. The list simply helps you to see how old a piece of code, or a book, is likely to
be.

| Standard | Some additions |
|---|---|
| C++11 | `auto`, `nullptr`, range-based `for`, lambdas, move semantics, `unique_ptr`, `override`, `= delete`, threads |
| C++14 | generic lambdas, `make_unique` |
| C++17 | structured bindings, `optional`, `if constexpr`, filesystem |
| C++20 | concepts, ranges, coroutines, modules |

## Idioms of this course and their successors

Everything you learnt has a newer form, and the idea behind it stays the same:

| Here | Later |
|---|---|
| private, undefined copy operations | `= delete` |
| `delete` in a destructor | `unique_ptr` |
| transfer of ownership by comment | a `unique_ptr` parameter |
| `MethodSlot` and `Signal` | `std::function` and lambdas |
| `Result` enum with a reference out-parameter | `optional` or a result type |
| array of fixed size with a count | `std::array` and a count |

## Move semantics in a paragraph

A **move** transfers a resource from an object that will not be used again, instead of copying it. It makes returning large
containers cheap and makes unique ownership expressible in the type system. A class that follows the "rule of zero" holds
resources only through members that manage themselves, and declares none of the special functions.

## Cost on small machines

Newer language features are often free at run time; newer **library** facilities are not necessarily free in size.
`std::function` may allocate, and containers bring code. The compiler is the limit first: check what yours supports
before planning around a feature.

## Your next step

Rewrite one small class of yours in C++11 and compare the two versions. You may be pleased by how much you already
understand.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
