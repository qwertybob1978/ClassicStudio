# 5. Arrays and strings: in depth

[Back to the chapter](../05-arrays-and-strings.md)

Welcome. Here you find out what your arrays and strings look like inside the machine, what safety checks cost, and why a
fair shuffle is harder than it looks.

## Arrays in memory

It pays to know what an array costs, because these machines have little memory.
An array is one unbroken run of elements; the index is turned into a distance from the start. For two dimensions
RetroBASIC stores row after row, so that in `DIM m(1 TO 3, 0 TO 3)` the element `m(2, 1)` lies at
(2 - 1) x 4 + 1 = 5 elements from the start.

| Declaration | Elements | Bytes |
|---|---|---|
| `DIM deck(51) AS BYTE` | 52 | 52 |
| `DIM score(51)` | 52 | 104 |
| `DIM name$(9)` | 10 | 810 (80 characters and a terminator each) |
| `DIM name$(9) AS STRING * 12` | 10 | 130 |

Bounds are constants, so all memory is reserved when the program starts. There is no `REDIM`. One array is limited to
32,767 bytes; `DIM a$(1000)` asks for 81,081 and is refused.

On DOS there is a second limit, which you may meet in a larger program. The program uses Open Watcom's large memory model, but static variables still share
one 64 KB segment (`DGROUP`) with the other data of the program. Two arrays of `DIM a(16000)` are each legal and
together too much: the linker reports `size of group DGROUP exceeds 64k`, and the IDE explains that the program is too
large. Use `BYTE` where the values allow, and shorter strings.

## The price of index checks

Each access with a variable index calls a small routine that compares the index with the bounds. A constant index is
checked at build time and costs nothing. `OPTION CHECKS OFF` removes the run-time test. Measured with Open Watcom for a
loop that does `a(i) = a(i) + i`, the machine code of the main program is 192 bytes with checks and 124 without; the
checked version also makes two calls in every round. The whole program differs by only 64 bytes.

Without checks a wrong index does not stop the program: it reads or overwrites whatever lies next in memory, and DOS
has no memory protection. Leave checks on until the program is correct and measurably too slow.

## Fixed-capacity strings

Interpreters of the home-computer era gave strings any length and kept them in a shared pool. Every new string consumed
space, and when the pool was full the interpreter paused to collect the unused pieces; Commodore BASIC V2 is notorious
for pauses of this kind. RetroBASIC instead reserves a fixed buffer for each string variable, ending in a zero byte as
in C. There is no pool, no pause and no fragmentation, and memory use is known in advance. The price is that unused room
is wasted and that a value longer than the capacity is an error (15), not a silent cut.

The same holds when a string is read from a file (see [chapter 6](06-data-and-files.md)).

Some consequences of the representation:

- `CHR$(0)` cannot be stored, since zero marks the end.
- `LEN` counts characters until the terminator, so its cost grows with the length. In a loop over a long string,
  compute it once: `n = LEN(s$)`. A `FOR` loop does this for you, because its limit is read once.
- `s$ = s$ + c$` builds the result in a temporary buffer and copies it back. Appending *n* characters one at a time
  therefore copies about *n* squared / 2 characters. For 80 characters it hardly matters.
- The result of joining strings can be at most 255 characters; a longer one stops the program with error 15.

`LEFT$`, `RIGHT$` and `MID$` are forgiving at the far end (`MID$("abc", 9)` is empty) and strict at the near one (a
start below 1 is error 5). `MID$` on the left of `=` overwrites characters in place and never changes the length.

## Shuffling

The method in the chapter is the *Fisher-Yates shuffle*, in the form given by Richard Durstenfeld in 1964: walk down the
array, and swap each place with a randomly chosen place at or below it. Each of the *n*! orders is equally likely if the
random numbers are fair.

```mermaid
flowchart LR
    A[i = 51] --> B[j = RND of i + 1]
    B --> C[swap i and j]
    C --> D[i = i - 1]
    D --> B
```

The diagram shows the loop: pick a partner no higher than the current place, swap, and move down one place.

The tempting variant, swapping each place with *any* place, is biased: with three cards it has 27 equally likely runs
for 6 orders, and 27 is not a multiple of 6. A second limit is the generator: its state has 65,535 values, so at most
65,535 different games exist, whereas a pack has about 8 x 10^67 orders. That is ample for a game and not for gambling.

## Sorting and searching

Which method is best depends on how much data you have and whether it is already in order.

| Method | Work for *n* items | Needs |
|---|---|---|
| linear search | about *n* / 2 comparisons | nothing |
| binary search | about log2 *n* | a sorted array |
| insertion sort | about *n* squared / 4 moves | nothing; fast when nearly sorted |

For the few dozen items of a small program, insertion sort is short and quick enough:

<!-- basic: d05a -->
```basic
CONST Last = 5
DIM a(Last)
DIM i, j, v

FOR i = 0 TO Last
  READ a(i)
NEXT
FOR i = 1 TO Last
  v = a(i)
  j = i - 1
  DO WHILE j >= 0
    IF a(j) <= v THEN EXIT DO
    a(j + 1) = a(j)
    j = j - 1
  LOOP
  a(j + 1) = v
NEXT
FOR i = 0 TO Last
  PRINT a(i);
NEXT
PRINT

DATA 31, 4, 15, 9, 26, 5
```

<!-- output: d05a -->
```text
 4  5  9  15  26  31
```

Note the `IF` inside the loop. Writing `DO WHILE j >= 0 AND a(j) > v` would be shorter; chapter 3's
[in-depth page](03-decisions-and-loops.md) explains why it is better not to rely on it.

## Further reading

- Donald Knuth, *The Art of Computer Programming*, volume 3, on sorting and searching.
- Jon Bentley, *Programming Pearls*.

## Your next step

Run the insertion sort above with your own numbers in the `DATA` line, and remember to change `Last` if you change how
many there are. Watching it work is the best way to understand it. Then continue with
[chapter 6](../06-data-and-files.md), where your data learns to survive the end of the program.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
