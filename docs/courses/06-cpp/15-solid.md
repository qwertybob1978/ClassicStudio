# 15. SOLID, and reviewing a design

## Goal

At the end you can review a design against five rules and say what each protects you from.

## Explanation

| Rule | In short | Broken when |
|---|---|---|
| **S**ingle responsibility | one reason to change | a class that reads the file, adds up and draws |
| **O**pen / closed | add without editing | a `switch` on the kind in five places |
| **L**iskov substitution | a derived class keeps the base's promises | `Square : Rectangle` that changes height with width |
| **I**nterface segregation | small interfaces | a `Sink` that also must `open`, `seek` and `beep` |
| **D**ependency inversion | rules depend on interfaces, not on hardware | `write_total` that calls `fopen` itself |

[`solutions/ch15.cpp`](solutions/ch15.cpp) shows the fifth: `write_total` sees a `Source` and a `Sink`, so the test
needs no file and no screen.

**Design lesson: review a design.** Ask for each class: what is its one job? What must change if the screen changes?
If the data comes from elsewhere?

**Coding standard rule.** Keep the model apart from the window, so tests need no screen.

**Practice: pair programming.** One types, one reviews; change over often. Alone: write, wait, then read it as a
stranger.

**Testing: testability.** A class that is hard to test usually breaks one of the rules.

## Follow along

Run `python build.py 15`. Then review `platforms/panelspp/examples/files`: find the interface that lets the file
manager be tested without a disk.

## Exercises

1. Write the broken version of the report (one function doing all) and list what you cannot test.
2. Review your own application against the table. Fix the worst point.

## Solutions

[`solutions/ch15.cpp`](solutions/ch15.cpp).

## What can go wrong

- Rules taken as laws. A 100-line tool needs no five interfaces.
