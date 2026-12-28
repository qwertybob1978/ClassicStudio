# 6. Data and files: in depth

[Back to the chapter](../06-data-and-files.md)

Welcome. This page is about keeping data: inside your program with `DATA`, and outside it in files. It also shows how to
protect your user's scores when something goes wrong.

## DATA: a file inside the program

`DATA` dates from the time when a student had no disk of their own. All items of all `DATA` lines, including those
inside subroutines, form a single list in the order in which they appear in the source, and `READ` walks along it.
`RESTORE label` moves to the first item after a label.

<!-- basic: d06a -->
```basic
READ a, b$
PRINT a; b$
RESTORE Second
READ a
PRINT a

DATA 1, "x, y"
Second:
DATA 3
```

<!-- output: d06a -->
```text
 1 x, y
 3
```

Numbers are converted when they are read: an item that is not a number gives error 13, and reading past the last item
gives error 4. A common safeguard is a marker value at the end of each table, or a count at its start.

## Text files

A text file is a sequence of bytes divided into lines. Systems disagree about how a line ends, which explains many
odd-looking files. DOS and Windows end a line with two bytes, carriage return (13)
and line feed (10); Unix uses the line feed alone, and the classic Macintosh used the carriage return alone. The DOS
runtime writes DOS line ends and ignores carriage returns when reading.

RetroBASIC has two ways to write and two to read, because files for people and files for programs have different needs.

| Statement | Writes or reads | Use it for |
|---|---|---|
| `PRINT #` | text; numbers without the spaces that `PRINT` puts around them | reports for people |
| `WRITE #` | items separated by commas, strings in quotes | data for `INPUT #` |
| `INPUT #` | one item, up to a comma or a line end | reading what `WRITE #` wrote |
| `LINE INPUT #` | a whole line | free text |

Up to four files may be open at once, numbered 1 to 4.

## What reading checks

The keyboard version of `INPUT` asks again after a mistake. A file cannot be asked again, so a value that does not fit
stops the program. Nothing is cut or changed silently:

| Found in the file | Result |
|---|---|
| a string longer than the variable (`INPUT #` or `LINE INPUT #`) | error 15 |
| text, or a number outside -32768 to 32767, where a number is needed | error 13 |
| text after the closing quote of a quoted item | error 13 |
| a number outside 0 to 255 for a `BYTE` | error 6 |
| an empty item where a number is needed | 0 |

Why so strict? A wrong value that slips through is much harder to find later than a clear error now. `READ` treats a
`DATA` item that is not a number just as strictly.

`WRITE #` doubles a quotation mark inside a string, the convention that comma separated
files commonly use, and `INPUT #` turns the pair back into one:

<!-- basic: d06b -->
```basic
q$ = CHR$(34)
OPEN "q.txt" FOR OUTPUT AS #1
WRITE #1, "a " + q$ + "big" + q$ + " dog", 5
CLOSE
OPEN "q.txt" FOR INPUT AS #1
LINE INPUT #1, raw$
PRINT raw$
CLOSE
OPEN "q.txt" FOR INPUT AS #1
INPUT #1, s$, n
PRINT s$; n
CLOSE
```

<!-- output: d06b -->
```text
"a ""big"" dog",5
a "big" dog 5
```

`LINE INPUT #` shows the line as it is stored, and `INPUT #` what was written. One thing cannot make the round trip: a
string that holds a line break, because the item ends there.

Checking the types is not checking the sense. A file may have been edited by hand, so test that the values are possible
ones after reading them.

## Errors and safety

Without `ON ERROR` a file error ends the program: 53 (not found), 55 (already open), 57 (device error), 62 (past the
end). Test `FILEEXISTS` before opening for input and `EOF` before reading.

Opening `FOR OUTPUT` empties the file at once. If the machine is switched off before `CLOSE`, the old table is gone and
the new one may be incomplete: the data is still in a memory buffer, and DOS updates the directory entry only when the
file is closed. Larger programs write a new file and then rename it over the old one. RetroBASIC has no rename
statement, so a simple protection is to write the table twice, to `SCORES.TXT` and `SCORES.BAK`, one after the other,
closing each, and to read the second when the first is missing or short.

```mermaid
flowchart TD
    A[write SCORES.TXT and close] --> B[write SCORES.BAK and close]
    B --> C[next run: read SCORES.TXT]
    C --> D{complete?}
    D -->|no| E[read SCORES.BAK]
    D -->|yes| F[use the table]
```

The diagram shows two copies written one after the other, so that at least one is whole when the program next starts.

## Names

A plain DOS file name has at most eight characters, a point and three more (`SCORES.TXT`), and no spaces. Upper and
lower case are the same. A name without a path is relative to the current directory, which is not necessarily the one
that holds the program. Keep names short if the program should also run on a Commodore or an Atari.

## Records

A high-score table keeps a name and a score together. Two arrays with a shared index are a *structure of arrays*. A record type would give an *array of structures*. The
first is perfectly respectable, and games use it for speed; its weakness is that every move, such as the one in `Add`,
must remember to move every field.

## Further reading

- [File formats](../../../retro-reference/file-formats.md) in this repository.
- Ray Duncan, *Advanced MS-DOS Programming*, on how DOS handles files.

## Your next step

Write a small file with `WRITE #`, then open it in the IDE and look at it. Nothing explains a file format as well as seeing
the bytes you made yourself. When you are ready, [chapter 7](../07-graphics.md) lets you draw.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
