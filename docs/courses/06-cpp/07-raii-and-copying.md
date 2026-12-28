# 7. RAII and copying

## Goal

At the end you can write a class that owns a resource safely, also when it is copied and when something fails.

## Explanation

**RAII** (resource acquisition is initialisation): take the resource in the constructor, give it back in the
destructor. Then every way out of a block gives it back, the early `return` too. `File` in
[`solutions/ch07.cpp`](solutions/ch07.cpp) closes its file; `pp::UiLock` in PanelsPP releases the drawing lock.

C++ copies objects for you, member by member. For an owner that is wrong: two objects would delete one block. The
**rule of three**: a class that needs a destructor, a copy constructor or a copy assignment needs all three, or forbids
copying:

```cpp
private:
    File(const File &);              // declared, never written
    File &operator=(const File &);
```

PanelsPP has `pp::NonCopyable` for this: derive from it.

**Design lesson: resource classes.** One class, one resource.

**Memory: exhaustion.** `operator=` first gets the new block and only then deletes the old one. When memory runs out the
object keeps what it had.

**Coding standard rule.** Acquire in a constructor and release in the destructor.

**Practice: collective ownership.** Anyone may improve any code; the tests make that safe.

**Testing: failure paths.** Test what happens when things go wrong: a folder that does not exist, self-assignment.

## Follow along

Run `python build.py 7`, then delete the copy constructor of `Buffer` and run again. What fails, and why may it even
crash?

## Exercises

1. Write `class Lock` with a counter in place of a real lock. *Check:* the counter is 0 after a function that returns
   early.
2. Make `Buffer` non-copyable instead. Which tests stop compiling?

## Your own application

From here on you build one application of your own to the end of the course. Choose now: a score keeper, an address
list, a small spreadsheet, a jukebox. Write five sentences on what it does, and make a folder with a `main.cpp` and a
test file that build with no warnings.

## What can go wrong

- `if (this != &other)` forgotten: `x = x` deletes the data before it copies it.
