# 32. UML with Mermaid

## Goal

At the end you can draw the four diagrams that explain a design, as text in your documents.

## Explanation

GitHub draws Mermaid blocks in Markdown. Draw to explain one thing; leave out what does not help.

**Class diagram**: what exists and who knows whom.

```mermaid
classDiagram
    Window <|-- StopwatchWindow
    StopwatchWindow *-- Stopwatch : owns
    Window o-- Widget : owns
    Widget <|-- Button
```

**Sequence diagram**: who calls whom, in time.

```mermaid
sequenceDiagram
    User->>Button: click
    Button->>StopwatchWindow: clicked
    StopwatchWindow->>Stopwatch: toggle(now)
    StopwatchWindow->>Label: set_text(time)
```

**State diagram**: chapter 14. **Component diagram**: the large parts.

```mermaid
flowchart LR
    program[Program] --> panelspp[PanelsPP]
    panelspp --> backend[Backend]
    backend --> lvgl[LVGL] --> screen[Screen]
```

**Design lesson:** an arrow from the model to the view in your picture is a fault in your design.

**Coding standard rule.** Names in diagrams are the names in the code.

**Practice: draw together,** throw away what has served.

**Testing: review the diagram against the code.**

## Follow along

Paste the class diagram into a Markdown preview and add `Label`.

## Exercises

1. Class and sequence diagram of your application's main story.
2. Draw PanelsPP's signal and slot classes from `signal.hpp`.

## What can go wrong

- One diagram of everything: nobody reads it.
