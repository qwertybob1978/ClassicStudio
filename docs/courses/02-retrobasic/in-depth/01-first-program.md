# 1. Installing and your first program: in depth

[Back to the chapter](../01-first-program.md)

Welcome. This page is for you if the chapter left you curious: where BASIC came from, what happens to your program on
its way to the screen, and why a few things behave as they do. Nothing here is needed for the course, so read what
interests you.

## Where BASIC comes from

BASIC (Beginner's All-purpose Symbolic Instruction Code) was designed at Dartmouth College by John Kemeny and Thomas
Kurtz; the first programs ran in 1964. Its purpose was to let students who were not engineers use a computer
themselves, through a terminal, and see a result within seconds rather than the next day. That purpose shaped the
language: few rules, readable words, and an answer to a mistake that a beginner could act upon.

A decade later the same qualities suited the first microcomputers. An interpreter small enough to sit in a few
kilobytes of memory could be both the programming language and the command line. Microsoft's first product was a BASIC
for the Altair 8800 (1975), and many home computers of the following years started straight into a BASIC prompt. The
IBM PC of 1981 carried one in ROM; DOS then came with BASICA or GW-BASIC and, later, QBasic, a cut-down relative of QuickBASIC.
RetroBASIC borrows its vocabulary chiefly from that Microsoft family: `PRINT`, `INKEY$`, `LOCATE`, `OPEN ... AS #1`,
and the run-time error numbers (9 for a subscript out of range, for instance) are those of GW-BASIC.

## Line numbers, and why they disappeared

You will still meet numbered listings in old books and magazines, so it helps to know what the numbers were for.
On a teletype there is no cursor to move about, so the early systems used a line number to say where a line belonged.
Typing `25 PRINT "X"` inserted a line between 20 and 30; typing `25` on its own deleted it. Numbers were thus an
*editing* device that also served as the target of `GOTO`. A screen editor makes the first job pointless, and named
labels do the second one better.

RetroBASIC accepts line numbers as labels only. Lines run in the order in which they are written, never sorted by
number; if a number is lower than an earlier one, the checker warns you:

```basic
10 PRINT "ten"
5 PRINT "five"
```

This prints `ten` and then `five`. An interpreter of the old kind would have printed them the other way round, which is
worth remembering when you type in a listing from a magazine.

A related trap catches many people: a word followed by a colon at the start of a line is a label, not a statement. `Beep2:` is obviously a
label, but so is the first word of `Count : Count` if `Count` is one of your own subroutines, and that first call then
silently does not happen. Write one call per line, or use `CALL`.

## Interpreter, compiler, translator

An *interpreter* reads your program while it runs and carries out each statement as it meets it. A *compiler* reads the
whole program first and produces another one. Home-computer BASIC was interpreted: easy to stop, inspect and change,
but every pass through a loop paid again for finding variables by name and decoding the statement.

RetroBASIC is a compiler, and an indirect one: it writes C, and an existing C compiler writes the machine code.

```mermaid
flowchart LR
    A[main.bas] --> B[check]
    B --> C[main.c and runtime]
    C --> D[Open Watcom]
    D --> E[program.exe]
    E --> F[DOSBox]
```

The diagram shows the BASIC source being checked, translated to C with its runtime files, compiled to a DOS program and
run in the emulator. [Chapter 11](11-generated-c.md) follows that path in detail.

The consequences are practical. A compiler sees the whole program at once, so you hear about many mistakes before the
program runs at all:

| | Interpreted BASIC | RetroBASIC |
|---|---|---|
| Spelling mistake in a rarely used branch | found when the branch runs | found before the program is built |
| `PRINT Hello` with no quotes | prints 0 | prints 0 (a variable comes into being) |
| `PRNT "x"` | `Syntax error` at run time | `Unknown statement or SUB PRNT.` at build time |
| Changing a variable while stopped | possible | not possible |

The second row is the price of variables that need no declaration. `OPTION EXPLICIT` removes it; see chapter 5.

## What is in the program file

Why is a one-line program thousands of bytes long? Because every program carries a runtime: the code that opens the
console, writes characters and ends tidily. Measured
with Open Watcom (`-bt=dos -1 -fpi87 -ml -ox -k8192`, the switches of the Hercules profile), a program that only
prints `Hi` is 14,296 bytes, and the greeting program of this chapter is 17,440 bytes. The difference is chiefly the
code that reads a line from the keyboard. Only the parts that your program uses are copied into the build, so a program
pays for windows or files only if it has them.

Note the `-1` and `-fpi87` switches: they are the defaults of the Hercules profile, which targets a NEC V20 with an 8087.
The V20 runs the 80186 instructions that a plain 8088 lacks. That is why the chapter has you choose 8088 / 8086 and an
automatic coprocessor in the Run menu; the choice is kept in `dos-compiler.cfg` in the project folder. The sizes on this
and later pages were measured with the Hercules defaults and differ a little with other settings and with later versions of the runtime.

## Pitfalls of text

The target machines have small character sets, which explains the first rule below.

- Only plain ASCII may appear between quotes. An accented letter or a typographic quotation mark pasted from a word
  processor is rejected, because the target machines cannot show it. Use `CHR$` for the characters of the PC code page
  that lie above 127 when you need them in data, bearing in mind that the console itself replaces codes outside 32 to
  126 by a space.
- A comment may follow a statement after an apostrophe. A space followed by `_` at the end of a line joins it to the
  next one.

## Further reading

- John Kemeny and Thomas Kurtz, *Back to BASIC*: the designers' own account.
- The [RetroBASIC reference](../../../retrobasic-reference.md).

## Your next step

Type the two-line example with the line numbers and run it. Seeing `ten` come out before `five` will fix the rule in your
memory better than reading it. Then carry on with [chapter 2](../02-variables.md): you are off to a good start.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
