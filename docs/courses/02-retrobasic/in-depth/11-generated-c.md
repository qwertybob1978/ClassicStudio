# 11. What happens to BASIC: the generated C: in depth

[Back to the chapter](../11-generated-c.md)

Welcome to the engine room. You will see the stages that turn your BASIC into C, read a piece of the result, and even
look one step lower, at assembly language. You do not need to know C to enjoy it; skim what looks strange.

## Why go through C

Why does RetroBASIC not write machine code itself? A compiler has a *front end*, which understands the language, and a *back end*, which writes machine code for one
processor. Writing good back ends for the 6502, Z80, 8086, 68000 and ARM would be years of work. C compilers for all of
them exist, so C serves as a portable assembly language. The early C++ compiler, Cfront, worked in the same way. The
costs are two compilers to run, error messages that could come from the second one, and some things that C cannot
express well.

## The stages

```mermaid
flowchart LR
    S[source] --> P[preprocessor]
    P --> L[lexer]
    L --> R[parser]
    R --> B[binder]
    B --> E[emitter]
    E --> C[main.c]
```

The diagram shows the order of the stages from BASIC source to one C file.

Knowing which stage complains helps you to find your mistake.

| Stage | Job | A mistake it reports |
|---|---|---|
| Preprocessor | `#INCLUDE` and `#IF` | a missing include file |
| Lexer | characters into words and numbers | `The string has no closing quote.` |
| Parser | words into a tree of statements | `IF without END IF.` |
| Binder | names, types, constants | `a is indexed from 0 to 3.` |
| Emitter | tree into C | none: all errors were caught before |

The binder also computes constant expressions, so `40 * 25` costs nothing at run time, and finds recursion.

## Reading main.c

The loop of this chapter becomes the following, with the `#line` directives left out:

```c
    v_total = 0;
    v_i = 1;
rb_top1: ;
    if (v_i > 10) goto rb_done1;
        v_total = RB_ADD(v_total, v_i);
    v_i = RB_ADD(v_i, 1);
    goto rb_top1;
rb_done1: ;
    rcon_write("Sum:");
    rb_print_number(v_total);
    rcon_put('\n');
    rb_end();
```

- Names carry prefixes (`v_`, `a_` for arrays, `s_` for subroutines) so that a BASIC name cannot collide with a C word.
- Loops are labels and `goto`. It looks primitive, but it gives `EXIT`, `CONTINUE`, `GOSUB` and loops one common form.
- `RB_ADD` casts through `unsigned`, because overflow of a signed number is undefined in C. The cast makes the numbers
  wrap round in the same way on every compiler.
- Each `#line` directive names the BASIC file and line, so that a message of the C compiler, and a debugger that
  understands the directive, point at your source.

Loop variables of the main program are `static`: they have fixed addresses, which is what a 6502 handles best.

No overflow check appears here: the emitter knows that the limit 10 is far from 32767 and leaves the test out. With a variable limit you will find an extra `if (... > 32766) goto ...`.

## The runtime

| Files | Needed when you use |
|---|---|
| `rb_core`, `retro_console` and the machine's console | always |
| `rb_print` | `PRINT` of numbers |
| `rb_input` | `INPUT`, `INKEY$` |
| `rb_str` | strings |
| `rb_data` | `DATA` |
| `rb_file`, `retro_file` | files |
| `rb_window`, `retro_window...` | windows |

Files named `retro_` form a C library that C programs may use directly; those named `rb_` add the behaviour that
belongs to BASIC, such as error numbers. This follows the rule of this repository that a feature is built in C first
and BASIC maps onto it.

## Looking one level lower

Open Watcom's disassembler `wdis` turns the object file into assembly language. For a loop over an array, the checked
program calls `rb_index_` before each access; with `OPTION CHECKS OFF` the compiler keeps the position in a register and
steps it by 2:

```text
L$2:
  mov   ss:_v_i,ax
  ...
  mov   dx,ss:_a_a[bx]
  add   dx,ax
  mov   ss:_a_a[bx],dx
  ...
  add   bx,0x0002
```

That second form is an optimization called *strength reduction*: a multiplication by the element size in each round is
replaced by an addition. It was done by the C compiler, not by RetroBASIC, which is the point of the design.

| Program, DOS, `-1 -fpi87 -ml -ox` | Size of the `.exe` |
|---|---|
| `PRINT "Hi"` | 14,296 bytes |
| the sum loop of this chapter | 14,330 bytes |
| array loop, checks on | 17,438 bytes |
| array loop, checks off | 17,374 bytes |

The array programs are larger chiefly because they also use `INPUT`.

## The answer to exercise 2

Did you try it first? The sum of 1 to 300 is 45,150, and 45,150 - 65,536 is -20,386. The formula *n*(*n* + 1)/2 does not rescue you:
`300 * 301 \ 2` wraps in the multiplication and prints 12382. Divide the even factor first: `150 * 301` still does not
fit, so this sum needs two variables, or a smaller unit.

## Further reading

- Alfred Aho, Monica Lam, Ravi Sethi and Jeffrey Ullman, *Compilers: Principles, Techniques, and Tools*.
- Robert Nystrom, *Crafting Interpreters*.
- The [developer manual](../../../developerManual.md) of this repository.

## Your next step

Open the `main.c` of one of your own programs and find one of your variables by its `v_` name. Once you have found it, the
rest is much less mysterious. One chapter to go: the [final project](../12-final-project.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
