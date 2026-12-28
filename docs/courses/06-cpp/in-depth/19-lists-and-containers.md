# 19. Lists and containers: in depth

[Back to the chapter](../19-lists-and-containers.md)

Welcome! Choosing where to keep your items is one of the most common decisions in programming. This page helps you make
it with open eyes.

## Choosing a structure

Why compare them? Because the best choice depends on what you do most often: reading, adding at the end or inserting in
the middle.

| Structure | Get by index | Insert at end | Insert in the middle | Remarks |
|---|---|---|---|---|
| fixed array | constant | constant, until full | linear | no allocation, best locality |
| growing array | constant | constant on average | linear | copies when it grows |
| linked list | linear | constant with a tail pointer | constant at a known node | a pointer per item |
| binary heap | first only | logarithmic | logarithmic | priority queue |

"Linear" means that the work grows with the number of items. For a handful of items, constants and simplicity matter more
than the growth rate.

## `pp::List`

It holds `Capacity` items by value, plus one spare item returned by `at` for a wrong index. That makes reading safe but
silent: a test should still check the index logic. Items are moved by assignment on removal, so the type must be
copyable.

## Iterator invalidation

Any reference or index into a container may be wrong after an insertion or removal. In `pp::List`, removing item 1 shifts
all later items down, so a remembered index now names another item. A selection should be adjusted, or items given stable
identifiers.

## Memory and locality

An array of values lies in one block; a list of separately allocated nodes is scattered, with an allocator header for each.
In a real-mode program each far pointer costs four bytes.

## The standard containers

C++98 offers `vector`, `deque`, `list`, `set` and `map`. They assume exceptions for allocation failure and add code to the
program; this course does not use them on the small targets.

## Your next step

For each list in your program, write down how many items it can really hold. With small numbers you can stay with the
simplest array and feel good about it.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
