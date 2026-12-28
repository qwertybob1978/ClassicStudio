# 13. Events: signals and slots: in depth

[Back to the chapter](../13-events.md)

Welcome! Signals let one part of a program speak without knowing who listens. Here you can see other ways to do the
same, how PanelsPP does it, and the places where you need care.

## Ways to call back

Why choose one over another? You trade safety checks by the compiler against code size, as you can see here:

| Technique | Type safe | Cost |
|---|---|---|
| function pointer with a `void *` context | no | smallest; common in C toolkits |
| interface object (virtual call) | yes | one object per listener |
| template holding object and method | yes | code per type |

## Pointers to members

A pointer to a member function is not a plain address: it must be able to denote virtual functions and to adjust `this`
under multiple inheritance. In our measurement its size was **6 bytes** with 16-bit Watcom, 12 with 32-bit Watcom, 8 with
68000 GCC and 16 with x64 GCC. It is called with `(object.*method)()`.

## PanelsPP's signal

`pp::Signal` (in `pp/signal.hpp`) keeps a singly linked chain of slot objects, which it owns. `connect` creates a
`MethodSlot<T>` and returns false when `new` returns null, a behaviour that relies on a non-throwing allocator. `emit`
walks the chain and calls each slot in the order of connection; `disconnect_all` deletes them.

```mermaid
classDiagram
    SlotLink <|-- Slot
    Slot <|-- MethodSlot
    Signal *-- SlotLink : owns
```

Note what it does not offer: there is no disconnection of a single slot, no tracking of the target's lifetime, and a slot
that empties its own signal during `emit` would leave the loop reading a deleted link. Its rule, stated in the header, is
that the object of a slot must live as long as the signal.

## Re-entrancy

A handler may cause the same event again, directly or through others. Guard against endless chains by announcing only real
changes, and decide what happens if the list of listeners changes during a notification: copy the list first, or mark
entries and remove them later.

## The pattern

This is the **Observer** of *Design Patterns*. Its variants differ in whether the message carries the new data ("push") or
merely says that something changed ("pull").

## Your next step

Read `pp/signal.hpp` from top to bottom. It is short, you now know every idea in it, and reading real code is a fine way
to learn.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
