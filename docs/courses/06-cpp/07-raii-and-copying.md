# 7. RAII and copying

## Goal

At the end you can write a class that owns something (memory, a file, a lock) and stays safe when it is copied and when
something goes wrong.

## Words you need

- **Resource**: something you take and must give back: memory, an open file, a lock.
- **RAII**: "resource acquisition is initialisation". Take the resource in the constructor, give it back in the
  destructor.
- **Copy constructor**: the constructor that makes a new object as a copy of another one.
- **Copy assignment**: the function that runs when you write `a = b` for objects that both exist already.

## RAII

A function that opens a file has many ways out: at the end, or at an early `return` after an error. In C you must close
the file on every way out. One forgotten way, and the file stays open.

In C++ you can let an object do it. Its destructor runs on **every** way out of the block (chapter 4):

<!-- quote: docs/courses/06-cpp/solutions/ch07.cpp -->
```cpp
bool save(const char *name, const char *text)
{
    File file(name, "wb");
    if (!file.ok()) return false;
    return fputs(text, file.get()) >= 0;
}
```

There is no `fclose` in this function, and that is the point. `File` opens the file in its constructor and closes it in
its destructor. PanelsPP does the same with `pp::UiLock`, which holds the drawing lock while it exists.

The idea has a long name, but the thought is simple: **tie each resource to one object, so that it cannot be
forgotten.** A class should look after one resource only; then it is easy to check.

## Copying

C++ can copy any object for you, member by member. For most classes that is fine. For a class that owns memory it is
dangerous. Think of a `Buffer` with a pointer `data_`. A member by member copy copies the **pointer**, not the block:

```mermaid
flowchart LR
    first["first.data_"] --> block["one block of memory"]
    second["second.data_"] --> block
```

Now two objects point at the same block. A change in one changes the other, and when both are destroyed, the block is
deleted **twice**. That can crash the program, often much later and in another place.

## The rule of three

So: a class that needs one of these three usually needs all three:

1. a destructor,
2. a copy constructor,
3. a copy assignment.

`Buffer` in [`solutions/ch07.cpp`](solutions/ch07.cpp) has all three. Its copy constructor asks for a new block and
copies the bytes. Its assignment does a little more:

- `if (this != &other)`: if you write `x = x`, there is nothing to do. Without this test the object would copy its data
  onto itself through a second block for no reason, and a careless version would delete the data before copying it.
- It gets the new block **first** and deletes the old one only when that worked. When memory runs out, the object keeps
  what it had. A half-changed object is much worse than an unchanged one.

The other choice is to **forbid copying**. Declare the two copy functions as `private` and do not write them. Then a
copy does not compile. PanelsPP gives you this in one step: derive your class from `pp::NonCopyable` (chapter 8 explains
deriving). Ask yourself: does a copy of this thing even make sense? For a file or a window it does not.

## Testing the failures

Do not only test that saving works. Test what happens when it does not: a folder that does not exist, an object assigned
to itself. These paths run rarely, so their bugs stay hidden for a long time.

A team in which everyone may improve any part of the code has **collective ownership** of the code. It works when tests
protect every part, so that a change that breaks something is noticed at once.

## Follow along

1. Run `python build.py 7`. You see `5 checks, 0 failed`.
2. Remove the copy constructor of `Buffer` and run again. On our PC the program then stopped without any message.
   Explain why. (Two objects share one block, and both delete it.) Put the constructor back.

## Exercises

1. **A counting lock.** Write `class Lock` whose constructor adds one to a counter and whose destructor takes one away.
   *Check:* after a function that returns early, the counter is 0.
2. **No copies.** Make `Buffer` non-copyable instead. *Check:* which tests no longer compile?

[Solutions](solutions/07-raii-and-copying.md)

## Your own application

From this chapter on you build one application of your own, to the end of the course. Choose now: a score keeper, an
address list, a small spreadsheet or a music box. Write five sentences about what it does. Make a folder with a
`main.cpp` and a test file that build with no warnings.

## Common mistakes

- Forgetting `if (this != &other)` in the assignment.
- Writing a destructor that deletes, and nothing else. Then copies delete the same block twice.
- Closing or deleting by hand what an object already looks after.

**In depth:** [background and reference for advanced readers](in-depth/07-raii-and-copying.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
