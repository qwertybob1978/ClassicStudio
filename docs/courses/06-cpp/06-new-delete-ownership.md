# 6. `new`, `delete` and ownership

## Goal

At the end you can make objects whose number you do not know in advance, and you can say for each one who must delete it.

## Words you need

- **Heap**: a part of memory from which a program asks for space while it runs.
- **`new`**: asks for memory and runs the constructor. **`delete`**: runs the destructor and gives the memory back.
- **Ownership**: the duty to delete an object.
- **Memory leak**: memory that is never given back, because nobody knows where it is any more.

## Why the heap?

An object on the stack ends with its block. Sometimes an object must live longer, or you only know at run time how many
you need: the notes of a tune that the user types, for example. Then you use the heap:

```cpp
Note *note = new Note(60);
/* ... use the note ... */
delete note;
```

`new[]` makes an array, and it goes with `delete[]`. Do not mix the two forms.

In standard C++, `new` reports a lack of memory with an exception. We do not use exceptions. On our old machines `new`
returns 0 (a null pointer) instead when there is no memory, so **check the result** before you use it. The `g++` on your
PC follows the standard: there, the program stops instead. The check does no harm on the PC, and it is needed on the
old machines.

## Who owns what?

This is the most important question about the heap. In C, many bugs come from two places that both think the other one
frees a block, or that both free it. So for every object on the heap, decide **one owner**, and let the owner's
destructor delete it.

In our solution the class `Tune` owns its notes:

<!-- quote: docs/courses/06-cpp/solutions/ch06.cpp -->
```cpp
    bool add(int pitch)
    {
        Note *note = new Note(pitch);
        if (note == 0) return false;
```

`add` creates a note and from then on the tune owns it. The diagram shows this. The filled diamond on the side of `Tune`
means **owns**: when the tune ends, its notes end too.

```mermaid
classDiagram
    class Tune {
        +add(pitch) bool
        +clear()
        +length() int
    }
    class Note {
        +pitch() int
    }
    Tune *-- Note : owns
```

`clear()` deletes all notes, and `~Tune` calls `clear()`. So a `Tune` on the stack cleans up everything by itself at the
end of its block. You write the cleaning once, and you cannot forget it later.

In [`solutions/ch06.cpp`](solutions/ch06.cpp), two private lines in the class (`Tune(const Tune &);` and the line
after it) forbid copying. Chapter 7 explains why
that is needed.

PanelsPP, the window library of this repository, uses the same rule: a window owns its widgets. When you write
`add(new pp::Label(...))`, you hand the label over, and you never delete it yourself.

## Memory on MS-DOS

A 16-bit DOS program has at most 640 KB for everything. In the "large" memory model a pointer has two parts, a
**segment** and an **offset**; this is called a **far pointer** ([course 1, chapter 9](../01-c/09-dos-memory.md)).
Many small blocks that are made and deleted all the time cut the free memory into small pieces, so that a larger block
no longer fits. So when you know the size in advance, prefer a member or a fixed array.

## Counting leaks

A leak does no harm in a test that runs for a moment, so you do not notice it. But a program that runs for hours fills
all memory. A simple way to find leaks: the constructor adds one to a counter, the destructor takes one away. At the end
of the test the counter must be 0.

## Read it together

Ask a second person to read your code and to point, for every `new`, to the `delete` that belongs to it. Working with
two people like this is called **pair review**. If they cannot find the line, you have found a bug before it happened.

## Follow along

1. Run `python build.py 6`. You see `6 checks, 0 failed`.
2. Remove the call to `clear()` in `~Tune` and run again. The count finds the leak. Put it back.

## Exercises

1. **Remove the first note.** Add `bool remove_first()`.
   *Check:* the count of live notes drops by one; on an empty tune it returns `false`.
2. **Lost.** A test does `new Note(1);` and keeps no pointer. Why can nobody delete this note? *Check:* the count stays 1.

[Solutions](solutions/06-new-delete-ownership.md)

## Common mistakes

- `delete` twice, or using an object after `delete`. If the pointer lives on, set it to 0 after `delete`.
- `delete` for memory that `new[]` made. C++ does not say what happens then: often only the first destructor runs, and
  the program may crash. Always pair `new[]` with `delete[]`.
- Returning early from a function and forgetting the `delete` below. Chapter 7 solves this.

**In depth:** [background and reference for advanced readers](in-depth/06-new-delete-ownership.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
