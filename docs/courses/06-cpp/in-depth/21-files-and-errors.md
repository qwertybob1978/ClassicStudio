# 21. Files and errors: in depth

[Back to the chapter](../21-files-and-errors.md) | Reference material for advanced readers.

## Return codes or exceptions

| | Return codes | Exceptions |
|---|---|---|
| visibility | every step shows its check | the normal path is uncluttered |
| forgetting | silent | the error propagates |
| cost | a test at each call | tables or set-up code, even when nothing is thrown |
| constructors | cannot report | can report |

Embedded and retro programs often disable exceptions for size and predictability. A program must then state its
convention and keep to it.

## Two-phase construction

A constructor that only sets safe values, followed by `bool start()`, reports failure without exceptions. The destructor
must cope with a half-started object, for example by testing pointers for null.

## `errno`

Many C library functions record the reason for failure in `errno`; read it immediately, since a later call may change it,
and only after a function has reported failure. `strerror` turns it into text.

## The DOS critical error handler

When a drive is not ready, DOS calls interrupt `24h`, whose default handler prints the famous question "Abort, Retry,
Fail?". A full-screen program normally installs its own handler so that the error comes back as a failed call.

## Saving safely

```mermaid
flowchart TD
    A[write a temporary file] --> B{written and closed}
    B -->|no| C[keep the old file]
    B -->|yes| D[replace the old file]
```

No method is proof against every interruption on a FAT disk; keeping a backup copy reduces what can be lost.

## Reading untrusted data

Check every count, length and index read from a file before use, and bound text with a width (`%79s`) or read lines with
`fgets`.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
