# 14. Modules: rules apart from drawing: in depth

[Back to the chapter](../14-modules.md)

Welcome! You have split your program into modules. Here you can take the idea further: hiding data in C, keeping
dependencies pointing the right way, and choosing where state should live.

## Opaque types: hiding in C

A header may declare a structure without saying what is inside it:

```c
typedef struct counter Counter;       /* incomplete type */
Counter *counter_new(int limit);
void counter_free(Counter *counter);
int counter_up(Counter *counter);
```

Only the source file defines `struct counter`, so no other file can read or damage its members. The price is that
callers can hold only pointers, so objects usually come from the heap or from a fixed pool inside the module. This is C's
form of information hiding, and the ancestor of the private members of C++.

## Cohesion and coupling

A module has good **cohesion** when its parts serve one purpose, and low **coupling** when it needs to know little about
others. Dependencies should point from the changeable to the stable: views and hardware code depend on the rules, never
the reverse.

```mermaid
flowchart TD
    A[main loop] --> B[rules]
    A --> C[view]
    C --> B
    C --> D[platform interface]
    D --> E[DOS implementation]
    D --> F[Amiga implementation]
```

The games of this repository follow this shape: one header per platform service, with an implementation for each machine
(see `src/ClassicMacIde.Core/Platforms/Source/Games`).

## Names

C has one namespace for external symbols, so a module prefixes its names: `money_clamp`, `depot_move`. Identifiers that
begin with an underscore followed by a capital letter, or with two underscores, are reserved to the implementation, as are
names beginning with an underscore at file scope; do not use them.

## Headers as contracts

A good header compiles on its own: it includes what it needs and nothing more. An easy check is to include each header
first in its own source file. Forward declarations (`struct game;`) reduce the number of includes and hence the amount
that must be rebuilt after a change.

## Splitting state

The games keep their state in `static` variables, which is simple and compact, and often produces tighter code on small
processors because addresses are fixed. A structure passed by pointer allows several instances, such as two players or a
saved copy for undo, and makes tests independent of one another. Neither is right for every program.

## Your next step

Include each of your headers first in its own source file and build. Any header that fails is missing something, and
now you know which one.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
