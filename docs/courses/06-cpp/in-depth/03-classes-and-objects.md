# 3. Classes and objects: in depth

[Back to the chapter](../03-classes-and-objects.md)

Welcome! You can now write a class. This page lets you look under the bonnet: what an object costs, what `this` is and
one famous trap. You will see that there is little magic in it.

## `class`, `struct` and layout

The two keywords differ only in default access (and in default inheritance access). We compared a `struct` and a `class`
with the same members and a non-virtual function: they had identical sizes with every compiler tried. So you never pay
for writing `class`. The sizes, in bytes, show what you do pay for:

| | Watcom 16 small | Watcom 32 | 68000 GCC | x64 GCC |
|---|---|---|---|---|
| empty class | 1 | 1 | 1 | 1 |
| `char` + `long` | 6 | 8 | 6 | 8 |

Member functions take **no room in the object**. An empty class has size 1 so that two objects never share an address
(a base class that is empty may be optimized away).

## `this`

Inside a member function, `this` points to the object. It is passed as a hidden argument, so `c.hit()` is in effect
`Counter_hit(&c)`. A `const` member function receives a `const Counter *`.

## Inline functions

A function defined inside the class body is implicitly `inline`. That is a permission to define it in several
translation units, not a command to expand it; the compiler decides.

## Access control

Access is checked **per class, not per object**: a member function may read the private members of another object of the
same class. The check happens at compile time only and is no security boundary.

## Static members

A `static` data member exists once for the class and must be defined in one `.cpp` file. A `static` member function has
no `this`, and can therefore be passed to C libraries as an ordinary function (in practice; strictly, C linkage is a
separate property).

## A trap: the most vexing parse

```cpp
Counter c();   // declares a function named c that returns a Counter
```

Both compilers here warned about this line. Write `Counter c;`.

## Your next step

Print `sizeof` for one of your own classes, add a member function and print it again. Seeing that the number stays the
same is very reassuring on a small machine.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
