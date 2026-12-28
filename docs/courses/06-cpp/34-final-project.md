# 34. Final project

## Goal

At the end your application is designed, written, tested and documented, and somebody else has used it.

## What to hand in

| Item | From chapter |
|---|---|
| Five to ten user stories with examples | 25 |
| A class diagram and one sequence diagram | 32 |
| Model classes without any window header | 17 |
| A window on PanelsPP | 16 |
| Unit and window tests, all passing, with no warnings | 3, 16 |
| Saving and loading, with errors reported | 21 |
| A DOSBox script with checked pictures of the screen | 30 |
| Doxygen comments, with no warnings | 31 |
| A build of one command | 33 |
| A user manual of one page | |

## The order of work

Do not finish one row of the table after another. Take your stories one at a time, and take each through every part:

```mermaid
flowchart LR
    A[story] --> B[model test]
    B --> C[model]
    C --> D[window]
    D --> E[try it in DOSBox]
    E --> A
```

Then you have a working program at every moment, and if time runs out you have fewer features, not a broken program.

## Before you call it done

1. It builds from a clean folder, on a second machine or in a second folder.
2. Every `new` has an owner that you can name.
3. The sanitiser reports nothing (chapter 29).
4. It runs under DOSBox on the 8088 build, or you say why it needs a 386.
5. Somebody else used it with only your manual.

The fifth is very useful and often skipped. Watch them, and do not help. Where they stop is what to repair.

## Look back

Which fault took the longest? Which practice would have found it sooner? Write three lines. This is how you get better
at the work, and not only at this program.

[Notes on the solutions](solutions/34-final-project.md)

## Common mistakes

- Leaving the tests and the manual to the last day.
- Adding one more feature when the old ones are not finished.

**In depth:** [background and reference for advanced readers](in-depth/34-final-project.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
