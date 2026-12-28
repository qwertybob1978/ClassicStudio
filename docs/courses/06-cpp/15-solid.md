# 15. SOLID, and reviewing a design

## Goal

At the end you can review a design with five rules, and say what each rule protects you from.

## Words you need

- **Review**: reading code or a design with care, to find weak points before they become bugs.
- **SOLID**: a name made from the first letters of five design rules.

## The five rules

| Rule | In plain words | You break it when |
|---|---|---|
| **S**ingle responsibility | a class has one job | one class reads the file, adds up and draws |
| **O**pen / closed | add new things without changing old code | the same `switch` on a kind is in five places |
| **L**iskov substitution | a derived class keeps the base class's promises | a square that changes its height with its width |
| **I**nterface segregation | interfaces are small | a printer interface also has to `beep` and `seek` |
| **D**ependency inversion | rules depend on interfaces, not on hardware | the report opens a file itself |

You have met most of them already: in chapters 3, 8, 9 and 10. SOLID gives them names, so that you can talk about them.

## An example of the last rule

<!-- quote: docs/courses/06-cpp/solutions/ch15.cpp -->
```cpp
void write_total(const Source &source, Sink &sink)
{
```

`write_total` adds amounts and writes one line. It reads from a `Source` and writes to a `Sink`, both interfaces. It does
not know about files or screens, so the test needs neither:

```mermaid
classDiagram
    class Source {
        +count() int
        +amount(i) long
    }
    class Sink {
        +line(text)
    }
    Source <|-- Amounts
    Sink <|-- Memory
```

## How to review

Ask these questions about each class:

1. What is its one job? If you need the word "and" to say it, it has two.
2. What must change when the screen changes? And when the data comes from somewhere else?
3. Can I test it without the machine?

A class that is hard to test usually breaks one of the rules. That is why testing and design belong together.

## Pair programming

In **pair programming** two people work at one computer: one types, the other reviews and thinks ahead, and they change
places often. When you are alone, write the code, wait a while, and then read it as if a stranger wrote it.

## Rules are not laws

A small tool of 100 lines does not need five interfaces. Use a rule when it solves a problem you have, or one you can see
coming.

## Follow along

1. Run `python build.py 15`. You see `2 checks, 0 failed`.
2. Read `platforms/panelspp/examples/files`. Find the interface that lets the file manager be tested without a disk.

## Exercises

1. **The broken version.** Write the report as one function that does everything. *Check:* list what you can no longer
   test.
2. **Your application.** Review it with the table, and repair the weakest point.

[Solutions](solutions/15-solid.md)

## Common mistakes

- Following the rules so strictly that a simple program becomes hard to read.
- Reviewing only the style. The formatter does that; review the ideas.

**In depth:** [background and reference for advanced readers](in-depth/15-solid.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
