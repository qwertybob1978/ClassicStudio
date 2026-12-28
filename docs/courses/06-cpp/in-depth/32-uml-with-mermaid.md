# 32. UML with Mermaid: in depth

[Back to the chapter](../32-uml-with-mermaid.md)

Welcome! A small, clear diagram can save a page of words. This page is your reference for the notation, with advice on
keeping pictures that everybody can see.

## Origins

The Unified Modeling Language grew from the methods of Grady Booch, James Rumbaugh and Ivar Jacobson, and was adopted by
the Object Management Group in 1997. It defines many diagram types; a few carry most everyday use.

## Class diagram notation

Keep this table beside you while you draw; each arrow tells your reader something different.

| Mermaid | UML meaning |
|---|---|
| `A <\|-- B` | B generalizes to A (inheritance) |
| `A <\|.. B` | B realizes interface A |
| `A *-- B` | composition: A owns B |
| `A o-- B` | aggregation |
| `A --> B` | association with direction |
| `A ..> B` | dependency |
| `"1" --> "*"` | multiplicity at each end |

Visibility marks are `+` public, `-` private, `#` protected and `~` package (the last has no C++ equivalent and renders
differently in some versions).

## Sequence diagrams

Use these when you want to show who calls whom, and in which order.

| Mermaid | Meaning |
|---|---|
| `A->>B` | a call or message |
| `B-->>A` | a reply |
| `loop ... end` | repetition |
| `alt ... else ... end` | alternatives |
| `opt ... end` | only if a condition holds |

A participant's name must avoid Mermaid's keywords: `box`, for instance, caused a parse error while this course was
checked. Give a short alias (`participant b as Box`).

## Keeping diagrams portable

Renderers differ in age. Themes, style directives and newer diagram types may fail; `flowchart`, `classDiagram`,
`sequenceDiagram` and `stateDiagram-v2` in plain form are widely drawn. The diagrams of these courses are limited to them,
and a test of the repository checks it.

## Models and code

A sketch explains; a blueprint prescribes; a generated diagram documents. Decide which you are drawing. Only the first is
cheap to keep, because it may be thrown away.

## Your next step

Draw the two or three classes you find hardest to explain. Show the picture to someone and listen to their first
question.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
