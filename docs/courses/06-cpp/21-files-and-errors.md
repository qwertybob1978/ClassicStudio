# 21. Files and errors without exceptions

## Goal

At the end your program saves and loads, and says what went wrong.

## Explanation

Without exceptions a function reports failure by what it returns. An `enum Result` with a value for each kind of
failure tells more than `false`. A value that must come back goes through a reference, and is changed **only when the
whole job worked**.

The File Manager (`examples/files`) reaches the disk through the interface `files::FileSystem`, so it can be tested
with a disk that exists only in memory.

**Design lesson: all or nothing.** Read into a temporary, check it, then assign.

**Coding standard rule.** Every result of the file system is checked, `fclose` too: a full disk shows there.

**Practice: stories for the bad days.** "When the disk is full, the old file is still there."

**Testing: failure paths.** A missing file, a damaged file, a folder that does not exist.

## Follow along

Run `python build.py 21`.

## Exercises

1. Save to `name.tmp` first and rename it over the old file. *Check:* a failed save leaves the old score.
2. Give `Result` a function `const char *message(Result)`, with a `switch` that names every value.

## Solutions

[`solutions/ch21.cpp`](solutions/ch21.cpp).

## What can go wrong

- DOS file names are 8 + 3 characters.
