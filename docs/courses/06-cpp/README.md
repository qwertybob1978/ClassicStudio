# Course 6: C++ and object-oriented design

This course is for you if you know some C, for example from [course 1](../01-c/README.md). You learn C++ as it is used
on our small machines, you learn to design programs with objects, you build programs with windows, and you learn how
people who program for a living work together.

The language is **C++98**, the older version of C++ that our compilers for old machines understand. The window programs
use [PanelsPP](../../../platforms/panelspp/README.md), our own library for windows. A **compiler** is a program that
turns the text you write into a program that a computer can run.

**Read this too:** [AI and programming: why you still learn it yourself](../ai-and-programming.md)
([in depth](../ai-and-programming-in-depth.md)).

## How a chapter works

Each chapter starts with a **goal**. Then comes the explanation, with code from this repository, and pictures where they
help. After that you **follow along** on your own computer, do the **exercises**, and read the **common mistakes**. From
chapter 7 on, you also build a program of your own.

## You need

- `g++`, the C++ compiler for your PC (MinGW on Windows), and Python 3 to run the solutions.
- For programs under MS-DOS: Open Watcom, the FreeRTOS kernel and DOSBox. See
  [installing tools](../../installing-tools.md).
- For chapter 29, WSL (Linux inside Windows). For chapter 31, Doxygen.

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
| 10 | [Interfaces and fakes](10-interfaces-and-fakes.md) |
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

The folder [`solutions/`](solutions/README.md) holds a test program for each chapter with code, and notes for every
chapter.

## In depth

For advanced readers there is a page of background and reference material for each chapter. It goes far beyond what
the course needs, and you can skip it.

| Page |
|---|
| [1. Your first C++ program](in-depth/01-first-program.md) |
| [2. References, `const` and overloading](in-depth/02-references-const-overloading.md) |
| [3. Classes and objects](in-depth/03-classes-and-objects.md) |
| [4. Constructors and destructors](in-depth/04-constructors-and-destructors.md) |
| [5. What a class shows: `const` and information hiding](in-depth/05-const-and-information-hiding.md) |
| [6. `new`, `delete` and ownership](in-depth/06-new-delete-ownership.md) |
| [7. RAII and copying](in-depth/07-raii-and-copying.md) |
| [8. Inheritance](in-depth/08-inheritance.md) |
| [9. Virtual functions](in-depth/09-virtual-functions.md) |
| [10. Interfaces and fakes](in-depth/10-interfaces-and-fakes.md) |
| [11. Composition: objects made of objects](in-depth/11-composition.md) |
| [12. Templates](in-depth/12-templates.md) |
| [13. Events: signals and slots](in-depth/13-events.md) |
| [14. State and strategy](in-depth/14-state-and-strategy.md) |
| [15. SOLID, and reviewing a design](in-depth/15-solid.md) |
| [16. The window system: program, window, controls](in-depth/16-the-window-system.md) |
| [17. Model and view](in-depth/17-model-and-view.md) |
| [18. Painting and timers](in-depth/18-painting-and-timers.md) |
| [19. Lists and containers](in-depth/19-lists-and-containers.md) |
| [20. Tasks and locks under FreeRTOS](in-depth/20-tasks-and-locks.md) |
| [21. Files and errors without exceptions](in-depth/21-files-and-errors.md) |
| [22. Using a C library from C++](in-depth/22-using-c-libraries.md) |
| [23. The same program on the Amiga: portability](in-depth/23-portability.md) |
| [24. Extreme Programming as a whole](in-depth/24-extreme-programming.md) |
| [25. User stories, the planning game, acceptance tests](in-depth/25-user-stories.md) |
| [26. Test levels and regression](in-depth/26-test-levels.md) |
| [27. Test design: black box, white box, coverage](in-depth/27-test-design.md) |
| [28. Static testing: reviews, warnings, analysis](in-depth/28-static-testing.md) |
| [29. Finding memory faults](in-depth/29-memory-faults.md) |
| [30. System tests in an emulator](in-depth/30-system-tests-in-an-emulator.md) |
| [31. Doxygen: a reference made from the code](in-depth/31-doxygen.md) |
| [32. UML with Mermaid](in-depth/32-uml-with-mermaid.md) |
| [33. Continuous integration and release](in-depth/33-continuous-integration.md) |
| [34. Final project](in-depth/34-final-project.md) |
| [35. Looking ahead: C++11 and later, on the PC](in-depth/35-looking-ahead.md) |

## Where the rules are

The [C++ coding standard](../../cpp-coding-standard.md) holds the rules the code follows. Theory about testing is shared
with [course 5](../05-requirements-testing/README.md) and is linked, not repeated.

## Reuse

You may reuse this course if you credit the author, **Maarten Roest**. See the [licence](../LICENSE.md).
