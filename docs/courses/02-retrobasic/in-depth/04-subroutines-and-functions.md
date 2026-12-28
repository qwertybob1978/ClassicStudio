# 4. Subroutines and functions: in depth

[Back to the chapter](../04-subroutines-and-functions.md)

Welcome. Splitting a program into routines is one of the most useful skills you can learn. This page tells you where
your variables live, what "by reference" really means, and how a routine can call itself.

## GOSUB, the ancestor

The first BASICs had `GOSUB line ... RETURN`: a jump that remembers where it came from. It has no name of its own, no
parameters and no local variables, so every routine shares every variable. RetroBASIC keeps it, translated into C as a
small array of return points; more than `OPTION GOSUBDEPTH` (16) open calls stop with error 7, and a `RETURN` without a
`GOSUB` gives error 3. `ON n GOSUB` chooses among several labels.

`SUB` and `FUNCTION` arrived in the BASICs of the 1980s. Their gain is not speed but *isolation*: a reader can
understand one routine without reading all the others.

## Where variables live

When a value is "lost" or changes by surprise, this table usually tells you why.

| Declared as | Visible in | Lifetime |
|---|---|---|
| first use or `DIM` in the main program | the main program only | the whole run |
| `DIM SHARED` in the main program | everywhere | the whole run |
| `CONST` in the main program | everywhere, unless a routine declares a local of the same name | fixed at build time |
| first use or `DIM` in a `SUB` | that `SUB` | emptied on every call |
| `STATIC` in a `SUB` | that `SUB` | the whole run |

The default protects you: a loop counter `i` in one routine cannot disturb the `i` of another. The cost is that
forgetting `SHARED` produces no error, only a second variable of the same name that starts at zero.

## By reference and by value

*By reference* hands over the address of the caller's variable; *by value* hands over a copy. BASIC, like Fortran, chose
reference as the default. It allows a routine to return several results, and spares copying a string, but it also means
that an innocent assignment to a parameter changes the caller's data.

```mermaid
sequenceDiagram
    participant M as main
    participant T as Twice
    M->>T: by reference: address of x
    T->>M: writes into x
    M->>T: by value: copy of x
    T-->>M: x is unchanged
```

The diagram shows that with a reference the routine writes into the caller's variable, whereas with a copy the caller's
variable stays as it was.

You can also force a copy at the call, by passing an expression rather than a plain variable. Parentheses are enough:

<!-- basic: d04a -->
```basic
x = 2
Twice x
PRINT x
Twice (x)
PRINT x
Both x, x
PRINT x

SUB Twice(n)
  n = n * 2
END SUB

SUB Both(p, q)
  p = p + 1
  q = q + 1
END SUB
```

<!-- output: d04a -->
```text
 4
 4
 6
```

The last call shows *aliasing*: `p` and `q` are two names for the one variable `x`, which is therefore increased twice.
An array element may be passed by reference; a whole array may not yet be passed at all, so declare it `SHARED`.

A variable passed by reference must have the parameter's type: a `BYTE` variable cannot stand in for an `INTEGER`
parameter. Declare the parameter `BYVAL`, or put the argument in parentheses.

## The function's name

Inside a `FUNCTION`, its name is a variable that holds the result, so you can build the result up step by step. It starts at 0 or empty. Reading it without
parentheses reads that variable, so `Count = Count + 1` adds one to the result so far; writing the name *with* arguments
calls the function again. A function without parameters is called without parentheses, as `Roll` is in the dice game,
and each mention is a fresh call. `Roll + Roll` is two throws, which have a different distribution from `2 * Roll`: 7 is
six times as likely as 2.

## Recursion

A routine that calls itself (recursion) must give each call its own variables, or one call would overwrite another. RetroBASIC notices recursion, including recursion
through a second routine, and places the locals of those routines on the processor's stack; the locals of all others
are fixed in memory, which is faster and smaller on 8-bit machines.

<!-- basic: d04b -->
```basic
PRINT Fact(7)
PRINT Fact(8)

FUNCTION Fact(BYVAL n)
  IF n <= 1 THEN
    Fact = 1
  ELSE
    Fact = n * Fact(n - 1)
  END IF
END FUNCTION
```

<!-- output: d04b -->
```text
 5040
-25216
```

8! is 40,320, which does not fit in an INTEGER, so the result wraps round without any warning. Check how large your
answers can become.

Depth is limited to 200 calls (32 on the small 8-bit compilers) and then stops with error 7. On DOS the program is
linked with an 8 KB stack, so a deep recursion with large local strings could exhaust the stack before reaching 200.
That follows from the build switches; I have not tried it.

## Design notes

- A routine should do one thing that its name describes. If the name needs "and", consider two routines.
- Prefer a `FUNCTION` that returns a value to a `SUB` that changes a shared variable: you can test it with a `PRINT`.
- Take `BYVAL` for numbers you only read. It states your intention and prevents the accident described above.

## Further reading

- David Parnas, *On the Criteria To Be Used in Decomposing Systems into Modules*.
- Steve McConnell, *Code Complete*, on routines.

## Your next step

Take one program that you wrote earlier and move one job into a `SUB` or a `FUNCTION` with a good name. Run it again and
compare. When it still works, you have done your first refactoring. [Chapter 5](../05-arrays-and-strings.md) is waiting
with lists and text.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
