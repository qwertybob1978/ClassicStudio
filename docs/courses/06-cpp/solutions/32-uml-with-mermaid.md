# Solutions for chapter 32

[Back to the chapter](../32-uml-with-mermaid.md)

For exercise 2 the classes are `SlotLink`, `Slot` derived from it, `MethodSlot` derived from `Slot`, and `Signal`, which
owns a chain of `SlotLink`s:

```mermaid
classDiagram
    SlotLink <|-- Slot
    Slot <|-- MethodSlot
    Signal *-- SlotLink : owns
```

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
