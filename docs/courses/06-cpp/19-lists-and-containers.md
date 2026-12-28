# 19. Lists and containers

## Goal

At the end you can keep many things without the heap and without overflow.

## Explanation

`pp::List<T, Capacity>` and `pp::Text<N>` have a fixed size. `add` returns false when full; `at` is safe for any index.
The task list (`examples/tasks`) and the mixer (`examples/mixer`) use them.

**Design lesson: make the limit a fact of the design.** "At most four tasks" is something the user can be told. Running
out of memory at a random moment is not.

**Coding standard rule.** Prefer a member or a fixed capacity to the heap.

**Practice: stories with numbers.** "The list holds 4 tasks" is a story you can test.

**Testing: empty, one, full, one too many.** The four cases of every container.

## Follow along

Run `python build.py 19`. Then look at `TaskList::add` and find the check for a full list.

## Exercises

1. Add `bool remove(int index)` to your copy of the task list. *Check:* the four cases.
2. Write a test that fills a `pp::Text<5>` with `"overflow"`. What is left?

## Solutions

[`solutions/ch19.cpp`](solutions/ch19.cpp).

## What can go wrong

- A large `List` as a local variable fills the small DOS stack. Make it a member.
