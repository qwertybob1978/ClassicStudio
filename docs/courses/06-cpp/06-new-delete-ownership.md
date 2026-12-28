# 6. `new`, `delete` and ownership

## Goal

At the end you can say, for every object on the heap, who deletes it.

## Explanation

`new Note(60)` asks for memory and runs the constructor. `delete note` runs the destructor and gives the memory back.
`new[]` goes with `delete[]`.

Without exceptions, `new` returns null when there is no memory. Check it.

**Design lesson: who owns what.** Ownership means the duty to delete. In [`solutions/ch06.cpp`](solutions/ch06.cpp) the
`Tune` owns its notes: `add()` creates them, `clear()` and the destructor delete them. In PanelsPP a window owns its
widgets: `add(new pp::Label(...))` hands the label over (see `platforms/panelspp/include/pp/window.hpp`).

**Memory: the heap on DOS.** A 16-bit program in the large model has pointers with a segment and an offset (**far
pointers**) and the heap is what is left of 640 KB. Small, many, short-lived blocks cut it into pieces. Prefer a member
or a fixed array when you know the size.

**Coding standard rule.** Every `new` has one owner, and the owner's destructor deletes it.

**Practice: pair review.** Let a second person read every `new` and point to its `delete`.

**Testing: leak counting.** The constructor adds one to a counter and the destructor takes one away. At the end of the
test the counter must be 0.

## Follow along

1. Run `python build.py 6`.
2. Remove the body of `~Tune` and run: the count finds the leak.

## Exercises

1. Add `bool remove_first()`. *Check:* the live count drops by one; on an empty tune it returns false.
2. Count the leaks of a test that calls `new Note(1);` and keeps no pointer. Why can nobody delete it?

## What can go wrong

- `delete` twice, or use after `delete`: set the pointer to null after deleting when the pointer lives on.
- `delete` for what `new[]` made: only the first destructor runs.
