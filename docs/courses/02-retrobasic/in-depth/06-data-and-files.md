# 6. Data and files: in depth

[Back to the chapter](../06-data-and-files.md) | Reference material for advanced readers.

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

A text file is a sequence of bytes divided into lines. DOS and Windows end a line with two bytes, carriage return (13)
and line feed (10); Unix uses the line feed alone, and the classic Macintosh used the carriage return alone. The DOS
runtime writes DOS line ends and ignores carriage returns when reading.

| Statement | Writes or reads | Use it for |
|---|---|---|
| `PRINT #` | what `PRINT` would show, with its spaces | reports for people |
| `WRITE #` | items separated by commas, strings in quotes | data for `INPUT #` |
| `INPUT #` | one item, up to a comma or a line end | reading what `WRITE #` wrote |
| `LINE INPUT #` | a whole line | free text |

Four files may be open, numbered 1 to 4.

## Where reading is lenient

The keyboard version of `INPUT` asks again after a mistake. A file cannot be asked again, and RetroBASIC does not
check much. Observed with the build used for this page:

<!-- basic: d06b -->
```basic
q$ = CHR$(34)
OPEN "q.txt" FOR OUTPUT AS #1
WRITE #1, "a " + q$ + "big" + q$ + " dog", 5
PRINT #1, "abc,40000"
PRINT #1, "a much longer line than ten characters"
CLOSE
OPEN "q.txt" FOR INPUT AS #1
DIM s$ AS STRING * 10
INPUT #1, s$, n
PRINT "["; s$; "]"; n
INPUT #1, n, m
PRINT n; m
LINE INPUT #1, s$
PRINT "["; s$; "]"
CLOSE
```

<!-- output: d06b -->
```text
[a ] 5
 0 -25536
[a much lon]
```

Three lessons follow:

1. `WRITE #` does not escape a quotation mark inside a string, so the value does not survive the round trip. Remove or
   replace quotes before writing.
2. Text where a number is expected reads as 0, and a number that is too large wraps.
3. A value longer than the string variable is cut short without a message.

A file may have been edited by hand, so check the values after reading them.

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

Two arrays with a shared index are a *structure of arrays*. A record type would give an *array of structures*. The
first is perfectly respectable, and games use it for speed; its weakness is that every move, such as the one in `Add`,
must remember to move every field.

## Further reading

- [File formats](../../../retro-reference/file-formats.md) in this repository.
- Ray Duncan, *Advanced MS-DOS Programming*, on how DOS handles files.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
