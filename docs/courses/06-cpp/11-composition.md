# 11. Composition: objects made of objects

## Goal

At the end you can build a whole from parts that it owns, and treat one part and a group of parts in the same way.

## Words you need

- **Composition**: a class that has other objects as its parts, and ends them when it ends.
- **Aggregation**: a class that only **knows** other objects; they live on without it.
- **Composite**: a pattern in which a group behaves like a single item.

## Owning and only knowing

There are two ways to have other objects, and you must decide which one you mean:

```mermaid
classDiagram
    class Folder
    class Entry
    class Team
    class Player
    Folder *-- Entry : owns
    Team o-- Player : knows
```

The filled diamond is composition: when the folder is deleted, its entries are deleted too. The empty diamond is
aggregation: when a team is deleted, the players still exist. The code looks almost the same (both hold pointers). The
difference is in the destructor, so write it down in a comment as well.

## A folder that holds folders

On a disk, a folder holds files and other folders. To get the size of a folder you add the sizes of everything in it.
[`solutions/ch11.cpp`](solutions/ch11.cpp) does this with one interface, `Entry`, that both files and folders follow:

<!-- quote: docs/courses/06-cpp/solutions/ch11.cpp -->
```cpp
    virtual long size() const
    {
        long total = 0;
        for (const Entry *e = first_; e != 0; e = e->next) total += e->size();
        return total;
    }
```

The folder asks each child for its size. It does not care whether the child is a file or a folder: a folder child does
the same again with its own children. This is the **composite** pattern. A **pattern** is a known answer to a problem
that comes back often.

```mermaid
classDiagram
    class Entry {
        +size() long
    }
    class File
    class Folder {
        +add(entry)
        +size() long
    }
    Entry <|-- File
    Entry <|-- Folder
    Folder *-- Entry : owns
```

## Who deletes the tree?

`add()` takes ownership. The folder's destructor deletes each child, and a child folder deletes its own children. So one
`delete` of the root frees the whole tree. The entries are joined by the `next` member inside each entry, so no extra
memory is needed for the list. PanelsPP's `Window` keeps its widgets in the same way.

## Simple design again

There is no `remove` and no `move` in this folder. Nobody needs them yet (chapter 3).

## Integration tests

A unit test checks one class. An **integration test** checks several classes working together, here a tree of three
levels.

## Follow along

1. Run `python build.py 11`. You see `2 checks, 0 failed`.
2. Count the `new`s in the test, and name the line that deletes each object.

## Exercises

1. **Count.** Add `virtual int count() const`, the number of files in the whole tree. *Check:* an empty folder gives 0.
2. **Itself.** What happens when a folder is added to itself? Make `add` refuse it.

[Solutions](solutions/11-composition.md)

## Common mistakes

- Adding one object to two folders: it is deleted twice. An owned thing has one owner.
- A very deep tree needs a deep stack, and DOS stacks are small.

**In depth:** [background and reference for advanced readers](in-depth/11-composition.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
