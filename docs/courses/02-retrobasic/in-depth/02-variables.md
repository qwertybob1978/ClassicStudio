# 2. Variables, expressions, input and output: in depth

[Back to the chapter](../02-variables.md)

Welcome. Here you can look closely at numbers and text: why `200 * 200` gives a strange answer, how division treats the
remainder, and where "random" numbers come from. You do not need any of it to continue the course.

## Names and types

Why does a text variable end in `$`? The suffix convention (`name$` for text) comes from Dartmouth and Microsoft BASIC, where it saved the interpreter a
declaration. Microsoft later added `%` (integer), `!` and `#` (single and double precision) and `&` (long). RetroBASIC
accepts `%` and `$`; `&`, `!` and `#` are reported as not available yet. `DEFINT`, `DEFBYT` and `DEFSTR` choose the type
of unsuffixed names by their first letter, a device that Fortran programmers will recognize.

Some rules that are easy to miss:

- Upper and lower case do not matter: `Total` and `TOTAL` are one variable.
- `n` and `n%` are the same integer; `n$` is a different variable, a string.
- A name has at most 40 characters and may not be that of a built-in function.

## Sixteen bits

An INTEGER is a 16-bit two's complement number: the top bit counts as -32768 instead of +32768. Arithmetic keeps only
the low 16 bits of a result, on every machine, so that a program behaves the same on a 6502 as on a 386.

| Expression | Result | Why |
|---|---|---|
| `32767 + 1` | -32768 | the carry runs into the sign bit |
| `200 * 200` | -25536 | 40000 - 65536 |
| `200 * 200 \ 2` | -12768 | the product wraps *before* the division |
| `ABS(-32768)` | -32768 | +32768 does not exist |
| `-32768 \ -1` | -32768 | the same reason; no error |

GW-BASIC reported an overflow here. RetroBASIC does not, because a check after every operation would cost code and time
on small processors. That means you have to look out for it yourself. Where a sum might grow large, keep it in smaller units, or split it into two variables (thousands
and the rest).

## Division and remainder

`\` and `/` both divide whole numbers. It matters what happens to the part that is left over, above all with negative
numbers. The quotient is cut off *towards zero*, and `MOD` takes the sign of the left
operand, so that `(a \ b) * b + a MOD b` is always `a`.

<!-- basic: d02a -->
```basic
PRINT 7 \ 2; -7 \ 2; 7 \ -2
PRINT 7 MOD 2; -7 MOD 2; 7 MOD -2
```

<!-- output: d02a -->
```text
 3 -3 -3
 1 -1  1
```

This can surprise you when you wrap a position round a screen with columns numbered 0 to 39. Moving left from column 0,
`(x - 1) MOD 40` gives -1, not 39. Add the width first: `(x + 39) MOD 40`.

A division by the constant zero is rejected when the program is built; by a variable that happens to be zero it stops
the program with error 11.

## Precedence

Precedence decides which part of an expression is worked out first. From the weakest binding to the strongest:

| Level | Operators |
|---|---|
| 1 | `XOR` |
| 2 | `OR` |
| 3 | `AND` |
| 4 | `NOT` |
| 5 | `=` `<>` `<` `>` `<=` `>=` |
| 6 | `+` `-` |
| 7 | `MOD` |
| 8 | `\` |
| 9 | `*` `/` `SHL` `SHR` |
| 10 | unary `-` and `+` |

`MOD` and `\` bind less tightly than `*`, as in Microsoft BASIC and unlike C. So `7 MOD 3 * 2` is `7 MOD 6`, which is 1,
and `100 \ 7 * 2` is `100 \ 14`, which is 7. Parentheses cost nothing; use them.

## Random numbers that are not random

A computer follows rules, so it cannot make up a number by chance. It calculates a series that only looks random.
`RND` uses an *xorshift* generator: a 16-bit state that is shifted and combined with itself three times. It needs no
multiplication, which matters on a 6502. It visits all 65,535 non-zero states before repeating, and `RND(n)` is the
remainder of the state divided by `n`.

| `RANDOMIZE` | Effect |
|---|---|
| not called, or `RANDOMIZE 0` | the same series on every run |
| `RANDOMIZE 7` | another fixed series, the same on every machine |
| `RANDOMIZE TIMER` | seeded from the machine's clock and from how often the keyboard has been polled |

The remainder method is slightly unfair when `n` does not divide 65,535. For `RND(6)` three faces occur 10,923 times in
a full cycle and three 10,922 times, which no player will notice. For `RND(30000)` the numbers 1 to 5535 occur three
times and all the others, 0 included, only twice: a serious bias. Keep `n` small compared with 65,535.

There are two further limits. Seeds 10860 and 10861 give the same series, because the generator may not start from
zero and replaces that state by one. And this is a generator for games: anyone who sees a few values can predict the
rest, so never use it for passwords.

## Reading input

`INPUT` reads one line and splits it at commas. A wrong number of values, or something that is not a number where one is
needed, prints `?Redo from start` and asks again, as GW-BASIC did. Enter on its own gives 0 or an empty string. Because
the comma separates values, `INPUT` cannot read `he, llo` into one string unless it is typed with quotes; `LINE INPUT`
takes the whole line.

## Printing numbers

So that tables line up without any work from you, a number is written with a leading space (or a minus sign) and a trailing space. The leading space keeps the columns of
positive and negative numbers aligned. `,` moves to the next zone of 14 columns; `;` adds nothing. For a number without
the spaces, use `LTRIM$(STR$(n))`.

## The guessing game, by numbers

Halving the range each time is a *binary search*. With `n` possible answers it needs at most as many guesses as `n` can
be halved: 7 for 100, 10 for 1000, 16 for 65,535. That is why the exercise's limit of seven tries is fair to a player
who halves, and hard on one who does not.

## Further reading

- George Marsaglia, *Xorshift RNGs* (Journal of Statistical Software).
- Donald Knuth, *The Art of Computer Programming*, volume 2, on random numbers.
- Henry Warren, *Hacker's Delight*, on two's complement and division.

## Your next step

Before you move on, try one line in the IDE: `PRINT 200 * 200`. Predict the answer first, then check it with the table
above. If you can explain it, sixteen-bit arithmetic holds no more surprises for you. Next comes
[chapter 3](../03-decisions-and-loops.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
