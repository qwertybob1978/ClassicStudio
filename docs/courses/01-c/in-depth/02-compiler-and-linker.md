# 2. Source files, compiler and linker: in depth

[Back to the chapter](../02-compiler-and-linker.md)

Welcome! When the linker complains, it helps a great deal to know what it is looking for. This page takes you a step
further into declarations, object files and libraries, so that those messages start to make sense.

## Declarations, definitions and translation units

A **declaration** says that a name exists and what its type is. A **definition** creates the thing: the code of a
function, or the storage of a variable. A header normally holds declarations only, so that any number of source files may
include it; each definition belongs in exactly one source file.

```c
extern int score;          /* declaration: somewhere there is an int */
int score = 0;             /* definition: here it is */
void greet(const char *);  /* declaration of a function */
```

You may also meet a third form. A file-scope `int score;` without `extern` or an initializer is a *tentative definition*. Some linkers merge several of
them into one variable and others report a duplicate, so keep them out of your headers.

## What an object file holds

Why look inside? Because nearly every linker message is about one of these four things.

An object file is not yet a program. It contains:

- **code** and initialized **data**;
- the size of the uninitialized data (traditionally called **BSS**);
- a **symbol table** of the names it offers and the names it needs;
- **relocations**: places that the linker must patch once addresses are known.

Open Watcom writes the OMF format that DOS tools have long used; Unix-like systems use ELF, and Windows uses COFF.
Objects from different compilers usually cannot be combined, because formats, name decoration and calling conventions
differ.

## Libraries

A static library is a collection of object files with an index. The linker takes only those members that resolve a name
it still needs, which is why a program that calls only `puts` does not carry the whole C library. With some linkers the
order of libraries matters, because each is searched at the moment it is met.

## Names and calling conventions

Open Watcom's default convention passes the first arguments in registers (`AX`, `DX`, `BX`, `CX`) and marks such
functions by adding an underscore to the name: hence `greet_` in the linker message of this chapter. Other conventions,
such as `__cdecl` (all arguments on the stack, the caller cleans up), can be selected for a function. Code written in
assembly language must follow whichever convention its callers use.

## Switches worth knowing (Open Watcom)

You will meet these in the build scripts of this repository. Knowing them lets you read a command line instead of copying
it and hoping.

| Switch | Meaning |
|---|---|
| `-bt=dos` | the target system |
| `-ms -mm -mc -ml -mh` | memory model: small, medium, compact, large, huge |
| `-wx`, `-we` | all warnings; warnings count as errors |
| `-ox`, `-os`, `-ot` | optimize: generally, for size, for speed |
| `-0` to `-6` | the oldest processor the code must run on |
| `-s` | leave out the stack overflow checks |

`wcc` compiles for 16-bit targets and `wcc386` for 32-bit ones; `wcl` and `wcl386` compile and link in one step.

## Looking for yourself

The disassembler `wdis` turns an object file back into assembly language. It is the quickest way to settle arguments
about what a compiler does:

```bat
wcc -bt=dos -ms -os -s greet.c
wdis greet.obj
```

The linker can also write a **map file** (`-fm=name.map` with `wcl`) that lists every segment and symbol with its
address and size, including the size of the stack.

## Your next step

Take any small program of yours, run `wdis` on its object file and find your function names in the listing. It is less
frightening than it sounds, and you will learn a lot in ten minutes.

## Further reading

- The Open Watcom documentation: the User's Guide and the Linker Guide.
- John Levine, *Linkers and Loaders*.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
