# 6. new, delete and ownership: in depth

[Back to the chapter](../06-new-delete-ownership.md)

Welcome! `new` and `delete` do two jobs each, and on small machines they behave a little differently from the textbook.
Here you can see what really happens, so that your programs stay safe on every target.

## What `new` does

A `new` expression first obtains raw memory by calling `operator new`, then runs the constructor. `delete` runs the
destructor and then calls `operator delete`. `new[]` and `delete[]` do the same for arrays; because the destructors of
all elements must run, the element count is usually recorded near the block. Mixing the forms is undefined behaviour.
`delete` on a null pointer does nothing.

## Failure

In standard C++98 a failed `new` **throws** `std::bad_alloc`; `new (std::nothrow) T` returns null instead. Small-machine
practice often differs. In our test with 16-bit Watcom (large model), `new char[30000]` returned null after 18 blocks,
and PanelsPP replaces `operator new` with a version that returns null (`platforms/panelspp/dos/memory.cpp`), so every
caller checks. Code written for that behaviour is **not** correct on a standard desktop compiler without `nothrow`.

## Replacing the allocator

`operator new` can be replaced globally, or per class for a pool of equal blocks:

```cpp
class Bullet
{
  public:
    static void *operator new(size_t size);
    static void operator delete(void *block);
};
```

**Placement new**, `new (buffer) T`, constructs an object in memory that you already own; you must then call the
destructor yourself.

## Ownership vocabulary

Why agree on words? Because most memory faults are two people, or two pieces of code, who disagree about who releases
an object.

| Word | Meaning |
|---|---|
| owner | must release the object |
| borrower | may use it while the owner lives, never releases it |
| transfer | ownership moves; the old owner forgets it |

State which applies in names, comments and diagrams. An interface that accepts a pointer and takes ownership should say
so, as `pp::Window::add` does.

## Deleting through a base pointer

Unless the base class has a virtual destructor, `delete base_pointer` on a derived object is undefined behaviour, and in
practice the derived destructor is skipped.

## Your next step

Draw your own program's objects and write "owner" or "borrower" on each arrow. Where you hesitate, you have found
something worth a comment.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
