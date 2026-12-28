# 7. RAII and copying: in depth

[Back to the chapter](../07-raii-and-copying.md)

Welcome! RAII is one of the most helpful ideas in C++, and you can use it for far more than memory. Let us look at it a
little more closely, including how to write a safe assignment.

## RAII

*Resource Acquisition Is Initialization*, a name usually credited to Stroustrup, binds the life of a resource to the life
of an object. It is effective because C++ destroys local objects on **every** exit from a scope. The resource need not be
memory: files, locks, screen modes and interrupt vectors all fit. Restoring a DOS keyboard interrupt in a destructor is a
good example of where it prevents a hung machine; note that destructors do **not** run when the program ends through
`abort`, a crash or (for local objects) `exit`.

## The rule of three

If a class needs a destructor, a copy constructor or a copy assignment operator, it very probably needs all three. The
compiler's own copies are memberwise: for a raw pointer that yields two owners and a double release.

```mermaid
flowchart LR
    A[original] --> M[one block]
    B[shallow copy] --> M
```

## Writing assignment safely

Assignment must survive `a = a`, and must not destroy the old value before the new one exists. **Copy and swap** does
both:

```cpp
Buffer &Buffer::operator=(const Buffer &other)
{
    Buffer copy(other);          // if this throws, *this is unchanged
    swap(copy);                  // exchange the pointers
    return *this;                // copy releases the old block
}
```

This relies on a copy that **throws** when it fails. Where `new` returns null instead, as on the small machines of this
course, you have to check that the copy got its memory before you swap, or you lose the old value.

## Forbidding copies

In C++98, declare the copy constructor and assignment `private` and leave them undefined. A use outside the class fails
to compile, one inside fails to link. PanelsPP's `NonCopyable` base does the same for every class that derives from it.
C++11 spells it `= delete`.

## Copies the compiler removes

Return value optimization lets the compiler omit a copy even when the copy constructor has visible effects; our `make()`
test printed zero copies. Do not put necessary work in a copy constructor.

## `auto_ptr` and after

C++98's `std::auto_ptr` transferred ownership on *copy*, which surprised containers and readers alike; it was deprecated
in C++11 in favour of `unique_ptr`, which transfers only by an explicit move.

## Your next step

Find one place where you still close or release something by hand, and give it a small class with a destructor. Enjoy
deleting the lines you no longer need.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
