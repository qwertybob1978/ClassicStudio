# 21. Files and errors without exceptions

## Goal

At the end your program saves and loads, and says what went wrong.

## Words you need

- **Exception**: a way in C++ to jump out of a function when something fails. We do not use it on our small machines.
- **Result**: the value a function returns to say whether it worked.

## Say what went wrong

`true` or `false` only says "it failed". An `enum` with a name for each kind of failure says why:

<!-- quote: docs/courses/06-cpp/solutions/ch21.cpp -->
```cpp
enum Result { OK, CANNOT_OPEN, CANNOT_WRITE, BAD_DATA };
```

The program can now tell the user "the file is not there" or "the disk is full", and the user knows what to do.

## All or nothing

<!-- quote: docs/courses/06-cpp/solutions/ch21.cpp -->
```cpp
    long value = 0;
    if (fscanf(file.get(), "%ld", &value) != 1 || value < 0) return BAD_DATA;
    score = value;
    return OK;
```

The function reads into its own variable first, checks it, and only then changes `score`. So after a failed load your
program still has the old, good value. A half loaded state is one of the hardest faults to find.

```mermaid
flowchart TD
    A[open the file] -->|fails| B[CANNOT_OPEN]
    A --> C[read into a new variable]
    C -->|not a number| D[BAD_DATA]
    C --> E[change the score]
    E --> F[OK]
```

## Closing can fail

The class `File` closes the file in its destructor (chapter 7). But when you **write**, the data may still be in memory,
and a full disk shows only when the file is closed. A destructor cannot report that. So `save_score` calls `close()`
itself and checks it. The destructor is the safety net for all other ways out.

The File Manager (`examples/files`) reaches the disk through the interface `files::FileSystem`, so its tests use a disk
that exists only in memory.

Write stories for the bad days too: "When the disk is full, my old file is still there." Then test each way of failing:
no file, a damaged file, a folder that does not exist.

## Follow along

Run `python build.py 21`. You see `7 checks, 0 failed`.

## Exercises

1. **Safe saving.** Save to a second file first, and rename it over the old file only when all went well. *Check:* a
   failed save leaves the old score.
2. **Messages.** Write `const char *message(Result)` with a `switch` that names every value.

[`solutions/ch21.cpp`](solutions/ch21.cpp) and [notes](solutions/21-files-and-errors.md)

## Common mistakes

- Not looking at what `fclose` returns after writing.
- Long file names. DOS allows 8 characters, a dot and 3 more.

**In depth:** [background and reference for advanced readers](in-depth/21-files-and-errors.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
