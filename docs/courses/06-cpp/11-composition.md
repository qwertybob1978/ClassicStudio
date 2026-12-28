# 11. Composition

## Goal

At the end you can build a whole out of parts that it owns, and treat one part and a group the same way.

## Explanation

In [`solutions/ch11.cpp`](solutions/ch11.cpp) a `Folder` is an `Entry` made of entries. Asking the root for its size
asks every part below it. This is the **composite** pattern.

**Design lesson: composite.** When a thing and a group of things answer the same question, give them one interface.

**Memory: owned children.** `add()` takes ownership. The folder's destructor deletes each child, and a child folder
deletes its own: one `delete` frees the tree. A list through a `next` member inside the entry needs no extra memory
block per link. PanelsPP's `Window` keeps its widgets so.

**Coding standard rule.** Say in a comment at the function when it takes ownership.

**Practice: simple design.** No "remove" or "move" until a user needs it.

**Testing: integration.** Unit tests check one class; an integration test checks classes together: a tree of three
levels.

## Follow along

Run `python build.py 11`. Count the `new`s and name the line that deletes each.

## Exercises

1. Add `virtual int count() const`: files in the whole tree. *Check:* an empty folder gives 0.
2. What happens if a folder is added to itself? Make `add` refuse it.

## Solutions

[`solutions/ch11.cpp`](solutions/ch11.cpp).

## What can go wrong

- Adding one object to two folders: it is deleted twice. An owned thing has one owner.
- A very deep tree uses a deep stack. DOS stacks are small.
