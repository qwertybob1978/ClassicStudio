# 7. Structures and enumerations: in depth

[Back to the chapter](../07-structures-and-enumerations.md)

Welcome! A structure is more than a list of its members: the compiler also decides where each one goes. That matters as
soon as you save data or share it between machines, so here you can see how it works.

## Padding and alignment

A processor often reads a value fastest, or only, when its address is a multiple of its size. Compilers therefore insert
unused **padding** bytes between members and at the end. You can see the effect in these sizes, measured with the compilers of this project, in bytes. Notice that only the order
of the members differs:

| Declaration | cc65 | Watcom 16 | Watcom 32 | 68000 | x64 |
|---|---|---|---|---|---|
| `struct {char; long; char;}` | 6 | 8 | 12 | 8 | 12 |
| `struct {long; char; char;}` | 6 | 6 | 8 | 6 | 8 |

Ordering members from large to small saves space on every target that aligns. The macro `offsetof` from `<stddef.h>`
reports where a member lies; use it instead of assuming. The consequence for files is plain: writing a structure with
`fwrite` produces a layout that another compiler may not read. Write each field explicitly, in a stated byte order.

## Bit-fields

A bit-field such as `unsigned flags : 3;` packs small values, but the order of the bits within the unit, the unit size
and the treatment of fields that cross a boundary are **implementation-defined**. Three fields of 3, 5 and 1 bits took 2
bytes with cc65 and 16-bit Watcom and 4 bytes with 32-bit compilers. For hardware registers and file formats, shifts and
masks are portable:

```c
colour = attribute & 0x0F;
background = (attribute >> 4) & 0x07;
```

## Enumerations

The integer type behind an `enum` is chosen by the compiler. In our measurement a two-value `enum` occupied 1 byte with
Watcom (16 and 32 bit) and cc65, and 4 bytes with GCC on the 68000 and x64. Watcom's `-ei` switch makes enumerations as
large as `int`. Do not store an `enum` directly in a file, and do not rely on its size in a structure.

C lets any integer be assigned to an enumeration variable, so a `default` case that reports an unexpected value is worth
having when data come from outside.

## Unions

A `union` overlays its members in the same storage and is as large as the largest. A **tagged union** adds a member that
says which alternative is valid:

```c
struct shape {
    enum { BOX, DISC } kind;
    union {
        struct { int w, h; } box;
        struct { int r; } disc;
    } u;
};
```

Reading a member other than the one last written is a subject the standards treat with care, and the result depends on
the representation; avoid it except where your compiler documents the behaviour.

## Initializers

C99 added **designated initializers**, `{ .strength = 10 }`, which survive the reordering of members. C89 compilers
accept only values in order.

## Data layout for small machines

An *array of structures* keeps each object's fields together. A *structure of arrays* keeps one array for each field. On
the 6502, indexing an array of bytes is very cheap (an index register), while computing the address of the n-th structure
needs a multiplication; structure-of-arrays code is therefore often markedly faster with cc65.

## Your next step

Take one structure from your own game, reorder its members from large to small and print `sizeof` before and after. It
is a pleasant way to get memory for free.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
