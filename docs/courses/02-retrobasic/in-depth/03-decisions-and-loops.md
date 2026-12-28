# 3. Decisions and loops: in depth

[Back to the chapter](../03-decisions-and-loops.md)

Welcome. This page goes behind `IF`, `FOR` and friends: why blocks replaced jumps, why true is -1, and exactly when a
loop stops. Dip in wherever a question of yours is waiting.

## From jumps to blocks

Why write blocks at all, when a jump can go anywhere? Early BASIC had `IF condition THEN line` and `GOTO`, and programs became webs of jumps. In 1966 Böhm and Jacopini showed
that sequence, choice and repetition suffice to express any flowchart; in 1968 Edsger Dijkstra's letter, published under
the heading *Go To Statement Considered Harmful*, argued that a reader should be able to tell from the program text
where execution has been. Block `IF`, `SELECT CASE` and `DO ... LOOP` reached Microsoft's BASICs with QuickBASIC in the
1980s, and RetroBASIC follows that style while keeping `GOTO` for old listings. A jump may leave a block but never enter
one: the checker refuses it, because, for a loop, the limit would not have been set up.

## Truth is a number

There is no boolean type. A comparison yields -1 for true and 0 for false, and a condition is true when it is anything
but 0. The choice of -1 is deliberate: in two's complement it is all ones, so that the bitwise operators `AND`, `OR`
and `NOT` double as logical ones.

The trick holds only for 0 and -1, and it is worth seeing what goes wrong with other values:

| Expression | Value | As a condition |
|---|---|---|
| `NOT -1` | 0 | false |
| `NOT 0` | -1 | true |
| `NOT 1` | -2 | **true** |
| `1 AND 2` | 0 | **false**, although both are true |
| `1 <= x <= 3` with `x = 5` | -1 | **true**: it is `(1 <= x) <= 3` |

So give a flag the value -1 or a comparison (`found = (n > 0)`), never 1, and write `n <> 0 AND m <> 0` when the values
are not flags.

## Is the second condition evaluated?

Do not rely on either answer. In an `IF`, where both sides are comparisons and the right side calls no function, the
generated C uses `&&`, so the right side is skipped when the left one is false. In an assignment, or when the right side
calls a `FUNCTION`, both sides are computed.

<!-- basic: d03a -->
```basic
DIM a(3)
i = 9
IF i <= 3 AND a(i) = 0 THEN PRINT "yes" ELSE PRINT "safe"
ok = i <= 3 AND a(i) = 0
PRINT "not reached"
```

<!-- output: d03a -->
```text
safe
Error 9 in line 4 (main.bas)
```

The same test is harmless in line 3 and fatal in line 4. When one test protects the other, nest two `IF` statements.

## The exact behaviour of FOR

The limit and the step are computed once, before the first round; changing the variables afterwards has no effect. The
test comes first, so `FOR i = 5 TO 1` runs no rounds at all and leaves `i` at 5. After a complete loop the counter is
one step past the limit.

```mermaid
flowchart TD
    A[set counter] --> B{past limit?}
    B -->|yes| F[continue after NEXT]
    B -->|no| C[body]
    C --> D{next step would overflow?}
    D -->|yes| F
    D -->|no| E[add step]
    E --> B
```

The diagram shows the test before the body and a second test that leaves the loop when adding the step would pass the
end of the integer range. Without that second test `FOR i = 32766 TO 32767` would wrap to -32768 and never end; with it
the loop runs twice and leaves `i` at 32767.

A constant `STEP 0` is rejected. A step held in a variable that is zero cannot be caught and loops for ever.

## Choosing a loop

Pick the loop that says what you mean; the next reader, often you, will thank you.

| You know | Write |
|---|---|
| how many times | `FOR` |
| the test must come before the first round | `DO WHILE` or `DO UNTIL` |
| the body must run at least once | `DO ... LOOP UNTIL` |
| the exit is in the middle | `DO ... EXIT DO ... LOOP` |

A loop has one condition, after `DO` or after `LOOP`, not both. `EXIT` and `CONTINUE` name the kind of loop
(`FOR`, `DO`, `WHILE`) and act on the innermost one of that kind.

## SELECT CASE

The value after `SELECT CASE` is computed once. The cases are tried from the top and the first match wins; there is no
falling through into the next one, unlike C's `switch`. A case may list values, ranges (`3 TO 9`) and relations
(`IS > 8`). Strings are compared byte by byte, so case matters and `"Zebra"` sorts before `"apple"`: apply `UCASE$` to
the value, as the quiz does. Because the ranges may overlap, put the narrow cases first.

The generated code is a chain of tests, not a jump table, so the cost grows with the number of cases. So if one case is
far more frequent than the rest, list it first.

## Further reading

- Edsger Dijkstra, the 1968 letter in *Communications of the ACM*.
- Donald Knuth, *Structured Programming with go to Statements*: the other side of the argument.

## Your next step

Try the table of truth values yourself: `PRINT NOT 1` is a small surprise that you will never forget once you have seen
it. Then take what you know to [chapter 4](../04-subroutines-and-functions.md), where your programs get parts with
names.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
