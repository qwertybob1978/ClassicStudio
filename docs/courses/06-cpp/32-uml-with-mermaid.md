# 32. UML with Mermaid

## Goal

At the end you can read and draw the diagrams that explain a design, as text in your own documents.

## Words you need

- **UML**, the Unified Modeling Language: an agreed set of symbols for drawing software designs.
- **Mermaid**: a tool that draws diagrams from a short text. GitHub and many editors draw it inside Markdown.
- **Notation**: what each symbol means.

## Why draw?

Code is read one file at a time. A design is about how the files fit together, and that is easier to see in a picture.
A diagram as text can be changed and compared like code. Draw each diagram to answer **one** question, and leave out
everything that does not help to answer it.

## Class diagram: what exists

```mermaid
classDiagram
    class Stopwatch {
        -unsigned long elapsed_
        -bool running_
        +toggle(now)
        +elapsed(now) unsigned long
    }
```

A box has three parts: the name, the data, and the functions. A `+` means public, a `-` means private, a `#` means
protected. A `struct` in C has only the middle part, with everything open. A class adds the functions, and can close the
data.

The lines between boxes each mean something else:

```mermaid
classDiagram
    Window <|-- StopwatchWindow : is a
    Painter <|.. CountingPainter : implements
    StopwatchWindow *-- Stopwatch : owns
    Team o-- Player : knows
    Cooldown --> Clock : uses
    Window ..> Event : depends on
```

| Line | Name | Meaning |
|---|---|---|
| hollow triangle, solid line | inheritance | the class is a kind of the other (chapter 8) |
| hollow triangle, dotted line | realisation | the class fills in an interface (chapter 10) |
| filled diamond | composition | the part ends together with the whole (chapter 11) |
| empty diamond | aggregation | the whole knows the part, which lives on without it |
| plain arrow | association | one object keeps hold of another |
| dotted arrow | dependency | one only uses the other for a moment, for example as a local variable |

Why so many? Because they answer different questions. Who deletes this? What breaks if I change that?

## Sequence diagram: who calls whom, and when

Each upright line is an object. Time goes down. A solid arrow is a call; a dotted arrow is what comes back:

```mermaid
sequenceDiagram
    participant User
    participant Button
    participant Window
    participant Stopwatch
    User->>Button: click
    Button->>Window: clicked
    Window->>Stopwatch: toggle(now)
    Window->>Stopwatch: elapsed(now)
    Stopwatch-->>Window: milliseconds
```

Use it when the **order** matters: creating and destroying objects (chapter 4), events (chapter 13), painting
(chapter 18).

## State diagram and flowchart

A **state diagram** shows the states of one thing and what moves it between them (chapter 14). A **flowchart** shows
steps and choices, or large parts and which part uses which:

```mermaid
flowchart LR
    A[program] --> B[PanelsPP]
    B --> C[backend]
    C --> D[LVGL]
    D --> E[screen]
```

## Keep them true

Use the names that are in the code. A diagram that no longer matches teaches the wrong thing, so check it when you
review the code, or throw it away when it has done its job. If an arrow goes from your model to your view, you have
found a fault in the design, not in the drawing.

Keep your diagrams simple: some Markdown viewers have an old Mermaid and cannot draw newer features.

## Follow along

Paste the second class diagram into a Markdown preview, and add `Button` as a kind of `Widget`.

## Exercises

1. **Your story.** Draw a class diagram and a sequence diagram of the main story of your application.
2. **Signals.** Draw the classes in `platforms/panelspp/include/pp/signal.hpp`.

[Notes on the solutions](solutions/32-uml-with-mermaid.md)

## Common mistakes

- One diagram with everything in it: nobody reads it.
- Using a diamond where a plain arrow is meant. The diamond says something about who deletes.

**In depth:** [background and reference for advanced readers](in-depth/32-uml-with-mermaid.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
