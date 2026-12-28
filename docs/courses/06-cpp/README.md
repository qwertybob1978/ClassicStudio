# 6. C++ and object-oriented design

For readers who know C ([course 1](../01-c/README.md)). You learn C++98 as it is used for our small machines, object
oriented design, building window programs with [PanelsPP](../../../platforms/panelspp/README.md), and working the way
professionals do.

Every chapter has a goal, an explanation on real code, one **design lesson**, one **coding standard rule**, one
**practice** (from Extreme Programming) and one **test**, then steps to follow, exercises with a check and what can go
wrong. From chapter 7 on you build an application of your own.

## You need

- `g++` on the PC (MinGW on Windows) and Python 3 for `solutions/build.py`.
- For MS-DOS: Open Watcom, the FreeRTOS kernel and DOSBox ([installing tools](../../installing-tools.md)).
- WSL for chapter 29's sanitisers; Doxygen for chapter 31.

## Part A: from C to C++

| # | Chapter |
|---|---|
| 1 | [The first C++ program: what changes from C](01-first-program.md) |
| 2 | [References, `const` and overloading](02-references-const-overloading.md) |
| 3 | [Classes and objects](03-classes-and-objects.md) |
| 4 | [Constructors and destructors](04-constructors-and-destructors.md) |
| 5 | [Getters, setters and `const` correctness](05-const-and-information-hiding.md) |
| 6 | [`new`, `delete` and ownership](06-new-delete-ownership.md) |
| 7 | [RAII and copying](07-raii-and-copying.md) |

## Part B: object-oriented design

| # | Chapter |
|---|---|
| 8 | [Inheritance](08-inheritance.md) |
| 9 | [Virtual functions](09-virtual-functions.md) |
| 10 | [Interfaces and abstract classes](10-interfaces-and-fakes.md) |
| 11 | [Composition](11-composition.md) |
| 12 | [Templates](12-templates.md) |
| 13 | [Events: signals and slots](13-events.md) |
| 14 | [State and strategy](14-state-and-strategy.md) |
| 15 | [SOLID, and reviewing a design](15-solid.md) |

## Part C: building applications with PanelsPP

| # | Chapter |
|---|---|
| 16 | [The window system: program, window, controls](16-the-window-system.md) |
| 17 | [Model and view](17-model-and-view.md) |
| 18 | [Painting and timers](18-painting-and-timers.md) |
| 19 | [Lists and containers](19-lists-and-containers.md) |
| 20 | [Tasks and locks under FreeRTOS](20-tasks-and-locks.md) |
| 21 | [Files and errors without exceptions](21-files-and-errors.md) |
| 22 | [Using a C library from C++](22-using-c-libraries.md) |
| 23 | [The same program on the Amiga: portability](23-portability.md) |

## Part D: working like a professional

| # | Chapter |
|---|---|
| 24 | [Extreme Programming as a whole](24-extreme-programming.md) |
| 25 | [User stories, the planning game, acceptance tests](25-user-stories.md) |
| 26 | [Test levels and regression](26-test-levels.md) |
| 27 | [Test design: black box, white box, coverage](27-test-design.md) |
| 28 | [Static testing: reviews, warnings, analysis](28-static-testing.md) |
| 29 | [Finding memory faults](29-memory-faults.md) |
| 30 | [System tests in an emulator](30-system-tests-in-an-emulator.md) |
| 31 | [Doxygen: a reference made from the code](31-doxygen.md) |
| 32 | [UML with Mermaid](32-uml-with-mermaid.md) |
| 33 | [Continuous integration and release](33-continuous-integration.md) |
| 34 | [Final project](34-final-project.md) |
| 35 | [Looking ahead: C++11 and later, on the PC](35-looking-ahead.md) |

## Solutions

In [`solutions/`](solutions/): one self-contained test program per chapter with code, built and run with

```
python build.py            all chapters
python build.py 3 16       these chapters
```

Testing theory shared with [course 5](../05-requirements-testing/README.md) is linked, not repeated. The
[C++ coding standard](../../cpp-coding-standard.md) holds the rules. [Licence](../LICENSE.md): you may reuse the course
if you credit the author, Maarten Roest.
