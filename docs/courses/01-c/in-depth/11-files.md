# 11. Files: in depth

[Back to the chapter](../11-files.md)

Welcome! Saving a game sounds easy, and it is, until the disk is full or the file is damaged. Here you learn what
happens underneath and how to design a file that survives.

## Buffering and failure

`fwrite` and `fprintf` normally copy into a buffer. The operating system receives the data when the buffer fills, on
`fflush` or on `fclose`. A full disk or a removed diskette may therefore be reported only by `fclose`, so its result must
be checked after writing.

## Text mode and binary mode

On DOS and Windows, a file opened in text mode translates each `'\n'` into the two bytes CR LF on writing, and back on
reading. A binary file opened without `"b"` is silently damaged. Unix-like systems make no difference, which is why the
fault often appears only after porting.

## The FAT file system in brief

A DOS disk divides its space into **clusters**. The *File Allocation Table* records, for each cluster, which cluster
comes next, so a file is a chain. A **directory entry** holds the name in the 8 + 3 form, attributes, date and time, the
first cluster and the size. The time is stored in 16 bits with a resolution of **two seconds**, so two writes close
together may carry the same stamp.

```mermaid
flowchart LR
    D[directory entry] --> A[cluster 2]
    A --> B[cluster 3]
    B --> C[cluster 7]
```

DOS also limits open files: a program has 20 handles by default, five of which are taken by the standard streams, and
the `FILES=` line of `CONFIG.SYS` limits the total.

## A file format that can grow

A robust format starts with a fixed **magic number**, a **version**, the **length** of the data and, preferably, a
**checksum** or CRC. Numbers are written byte by byte in a stated order:

```c
static void put_u16(FILE *f, unsigned value)
{
    fputc(value & 0xFF, f);
    fputc((value >> 8) & 0xFF, f);
}
```

A reader rejects an unknown version with a clear message and never trusts a length or an index from a file without
checking it.

## Saving safely

Write the new contents to a second file, close it and check the result, then replace the old file. The C function
`rename` behaves differently across systems when the target already exists (on DOS it fails), so the old file must be
removed or renamed first; keeping it as a backup until the rename succeeds is the cautious order.

See also the repository's [file formats](../../../retro-reference/file-formats.md) notes.

## Your next step

Give your own save file a magic number and a version byte, then change one byte with a hex editor and check that your
program refuses it politely.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
