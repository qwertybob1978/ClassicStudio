# 1. Installing, and the first build: in depth

[Back to the chapter](../01-first-build.md)

Welcome! You have built your first program, and perhaps you wonder where all of this comes from. Here you can find out:
a little history, what really happens between your text and a running program, and why DOS behaves as it does. Read what
interests you; you need none of it to carry on.

## Where C comes from

C was developed by Dennis Ritchie at Bell Labs in the early 1970s, alongside the Unix system. It grew out of two earlier
languages, B and BCPL, and its central aim was practical: an operating system should be writable in something
higher than assembly language without giving up control of the machine. That aim explains most of what surprises a
newcomer. C does little behind your back; an array carries no length, an integer has the size that suits the processor,
and memory that you ask for stays yours until you return it.

The book by Kernighan and Ritchie, *The C Programming Language* (1978), served as the definition for a decade. The
language was then standardized. You will find these names useful, because they tell you which features your compiler may lack:

| Name | Year | Remarks |
|---|---|---|
| C89 / C90 | 1989 / 1990 | ANSI, then ISO; prototypes, `const`, `volatile` |
| C99 | 1999 | `//` comments, declarations anywhere, `<stdint.h>`, `inline`, `long long` |
| C11 | 2011 | threads, atomics, `_Static_assert` |
| C17 | 2018 | corrections only |
| C23 | 2024 | `true`, `false` and `nullptr` as keywords; two's complement required |

Compilers for old machines rarely implement a whole later standard. Open Watcom accepts much of C99 when asked
(`-za99`); cc65 is closer to C89 with extensions. Portable code for this repository therefore stays conservative.

## From text to a running program

```mermaid
flowchart LR
    A[source file] --> B[preprocessor]
    B --> C[compiler]
    C --> D[object file]
    D --> E[linker]
    E --> F[executable]
    F --> G[loader of the operating system]
```

The **preprocessor** handles lines that begin with `#`: it pastes in header files and replaces macros. The **compiler**
translates one such expanded file, the *translation unit*, into machine code with unresolved names. The **linker**
combines the units with library code and fixes the addresses. Finally the **loader** (under DOS, part of the `EXEC`
function) places the program in memory and jumps to it.

## The two kinds of DOS program

Why should you care? The kind of program decides how large it can grow, and you will meet both on old machines.

| | `.COM` | `.EXE` |
|---|---|---|
| Layout | a bare memory image | a header, then code and data |
| Size | at most about 64 KB | limited by memory |
| Loaded at | offset `100h` of one segment | wherever there is room |
| Relocation | none | a table of addresses to adjust |

The 256 bytes below offset `100h` hold the *Program Segment Prefix*, which contains among other things the command
line. An `.EXE` file starts with the two letters `MZ`, commonly said to be the initials of Mark Zbikowski, a developer
at Microsoft.

## DOSBox is not DOS

DOSBox emulates the processor, the display, the sound hardware and the functions that DOS offered, so that old programs
run unchanged. It is not a copy of MS-DOS, and timing in particular differs from any real machine: its `cycles` setting
decides how fast the emulated processor runs. A program that works in DOSBox should still be treated as untested on
real hardware.

## Exit codes

The value returned from `main` becomes the program's *exit code*. A batch file can test it with `if errorlevel 1`, which
is true when the code is 1 **or higher**; test the highest values first. This repository's build scripts and test
drivers rely on exit codes to detect failure, which is why a test program returns a non-zero value when a check fails.

## Your next step

Try `-za99` with Open Watcom on a small program that declares a variable in the middle of a block, then build it again
without the switch. Seeing the difference yourself makes the table above easy to remember.

## Further reading

- Kernighan and Ritchie, *The C Programming Language*.
- Harbison and Steele, *C: A Reference Manual*.
- The committee drafts of ISO/IEC 9899, such as N1256 for C99, are freely available.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
