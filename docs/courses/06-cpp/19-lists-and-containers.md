# 19. Lists and containers

## Goal

At the end you can keep many things without asking for memory while the program runs, and without overflow.

## Words you need

- **Capacity**: how many items a container can hold at most.
- **Overflow**: writing more than there is room for.

## A list with a fixed size

`pp::List<T, Capacity>` and `pp::Text<N>` are templates (chapter 12). The number in the angle brackets is their size,
and it never changes. For a list, `add` returns `false` when the list is full, and `at` is safe for every index: for a
wrong one it gives an empty item. A text simply cuts off what does not fit.

The task list of the examples keeps the same promise in its own way: it holds an array of four tasks and a count.

```mermaid
classDiagram
    class List {
        -items_
        -int count_
        +add(item) bool
        +remove_at(index) bool
        +at(index)
    }
    class TaskList {
        -Task items_
        -int size_
        +add(name) bool
    }
    TaskList *-- Task : owns up to 4
```

## Why a fixed size?

A list that grows must ask for more memory, copy everything over, and may fail at any moment on a small machine. A
fixed list cannot fail by surprise. The limit becomes a fact of your program that you can tell the user: "at most four
tasks".

You pay for it: the room is used even when the list is empty. So choose the number with care.

## Four tests for every container

Test it **empty**, with **one** item, **full**, and with **one too many**:

<!-- quote: docs/courses/06-cpp/solutions/ch19.cpp -->
```cpp
    for (int i = 0; i < tasks::TaskList::CAPACITY; ++i) CHECK(list.add("work"));
    CHECK(!list.add("too much"));
```

The test uses the name `CAPACITY`, not the number. If you change the limit, the test is still right.

It also helps to write the limit in the user's story: "the list holds 4 tasks" is a sentence you can test.

## Follow along

1. Run `python build.py 19`. You see `12 checks, 0 failed`.
2. Open `platforms/panelspp/examples/tasks/task_list.hpp` and find the check for a full list.

## Exercises

1. **Remove.** Add `bool remove(int index)` to your own copy of the task list. *Check:* the four cases.
2. **Cut off.** Put `"overflow"` into a `pp::Text<5>`. What is left? Write the test first.

[`solutions/ch19.cpp`](solutions/ch19.cpp) and [notes](solutions/19-lists-and-containers.md)

## Common mistakes

- A large `List` as a local variable fills the small stack of a DOS program. Make it a member.
- Not looking at what `add` returns.

**In depth:** [background and reference for advanced readers](in-depth/19-lists-and-containers.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
