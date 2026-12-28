# 4. Constructors and destructors: in depth

[Back to the chapter](../04-constructors-and-destructors.md)

Welcome! Constructors and destructors run without being called, so it pays to know exactly when. Here you find the
order, and the few places where it can catch you out.

## The order of construction

Why does the order matter? Because one member may use another while it is being made, and then the other must already
exist.

1. virtual base classes, then direct base classes in the order they are listed in the class;
2. non-static members **in the order of their declaration**, whatever the order of the initializer list;
3. the constructor body.

Destruction runs in exactly the reverse order. We checked point 2: with members declared `second`, `first` but listed
`first`, `second`, both compilers constructed `second` first. GCC can warn (`-Wreorder`).

```mermaid
sequenceDiagram
    participant D as Derived
    participant B as Base
    participant M as Members
    D->>B: construct
    D->>M: construct in declaration order
    D->>D: run the body
```

## Initialization against assignment

The initializer list **constructs** members; assignments in the body first construct them by default and then overwrite
them. `const` members, references and members without a default constructor can only be set in the list.

## Virtual calls during construction

While the base constructor runs, the object is a base object: a virtual call reaches the base version. Our test printed
`B` when `who()` was called from the base constructor of a derived object. The same holds in destructors. A pure virtual
function reached in this way is undefined behaviour, often seen as a "pure virtual call" abort.

## Static objects

Objects with static storage are constructed before `main` and destroyed after it. Within one translation unit the order
follows the source; **between** units it is unspecified, the "static initialization order" problem. The course's rule of
no global objects with constructors avoids it. A function-local `static` is constructed when the function is first
called.

## Temporaries

Returning an object by value may or may not copy it; compilers are permitted to construct the result directly in the
caller's storage. In our test `make()` performed no copy with either compiler.

## Your next step

Give two small classes a `printf` in constructor and destructor, put them in a third class and watch the order. Then
swap the two declarations and watch it change.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
