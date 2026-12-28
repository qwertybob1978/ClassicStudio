# Course 2: RetroBASIC

You learn to program in **RetroBASIC**, the BASIC of ClassicStudio. BASIC is a programming language that was made for
beginners. RetroBASIC is **compiled**: the IDE turns your program into a program for the target computer. In this course
the target is an MS-DOS PC in DOSBox.

You need no earlier programming experience. This course is separate from the C course; you can take either one first.

**Read this too:** [AI and programming: why you still learn it yourself](../ai-and-programming.md)
([in depth](../ai-and-programming-in-depth.md)).

## What you need

- ClassicStudio, with **Open Watcom** and **DOSBox-X** (*Help > Install tools* can install them). The IDE starts the
  emulator for you with **Build & Run**.
- The [RetroBASIC reference](../../retrobasic-reference.md). Keep it open. In the editor, **F1** on a word opens its entry.

## What RetroBASIC does not do yet

This course teaches only what works today. There are no decimal numbers, no sound except a beep, no joystick or mouse,
and bitmap graphics exist only for the Commodore 64 and 128. The reference lists the rest under "Not available yet".

## Chapters

| No. | Chapter | Solutions |
|---|---|---|
| 1 | [Installing and your first program](01-first-program.md) | [solutions](solutions/01-first-program.md) |
| 2 | [Variables, expressions, input and output](02-variables.md) | [solutions](solutions/02-variables.md) |
| 3 | [Decisions and loops](03-decisions-and-loops.md) | [solutions](solutions/03-decisions-and-loops.md) |
| 4 | [Subroutines and functions](04-subroutines-and-functions.md) | [solutions](solutions/04-subroutines-and-functions.md) |
| 5 | [Arrays and strings](05-arrays-and-strings.md) | [solutions](solutions/05-arrays-and-strings.md) |
| 6 | [Data and files](06-data-and-files.md) | [solutions](solutions/06-data-and-files.md) |
| 7 | [Drawing and moving shapes](07-graphics.md) | [solutions](solutions/07-graphics.md) |
| 8 | [The keyboard: a paddle game](08-keyboard.md) | [solutions](solutions/08-keyboard.md) |
| 9 | [Time and sound](09-time-and-sound.md) | [solutions](solutions/09-time-and-sound.md) |
| 10 | [Windows and forms](10-windows.md) | [solutions](solutions/10-windows.md) |
| 11 | [What happens to BASIC: the generated C](11-generated-c.md) | [solutions](solutions/11-generated-c.md) |
| 12 | [Final project](12-final-project.md) | [solutions](solutions/12-final-project.md) |

## In depth

For advanced readers there is a page of background and reference material for each chapter. It goes far beyond what
the course needs, and you can skip it.

| Page |
|---|
| [1. Installing and your first program](in-depth/01-first-program.md) |
| [2. Variables, expressions, input and output](in-depth/02-variables.md) |
| [3. Decisions and loops](in-depth/03-decisions-and-loops.md) |
| [4. Subroutines and functions](in-depth/04-subroutines-and-functions.md) |
| [5. Arrays and strings](in-depth/05-arrays-and-strings.md) |
| [6. Data and files](in-depth/06-data-and-files.md) |
| [7. Drawing and moving shapes](in-depth/07-graphics.md) |
| [8. The keyboard: a paddle game](in-depth/08-keyboard.md) |
| [9. Time and sound](in-depth/09-time-and-sound.md) |
| [10. Windows and forms](in-depth/10-windows.md) |
| [11. What happens to BASIC: the generated C](in-depth/11-generated-c.md) |
| [12. Final project](in-depth/12-final-project.md) |

In some chapters the text shows what a program prints and what you type. These runs were checked automatically with the
same input. Numbers from `RND` are the same on every machine for the same seed.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
