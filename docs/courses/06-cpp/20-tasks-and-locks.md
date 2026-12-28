# 20. Tasks and locks under FreeRTOS

## Goal

At the end you know why programs of the desktop can disturb each other and how a lock prevents it.

## Explanation

Each program of MS-DOS Panels is a FreeRTOS **task** ([course 3](../03-freertos/README.md)). The system switches
between them at any moment. The screen library may only be used by one task at a time.

```cpp
{
    pp::UiLock lock(backend);   // taken
    /* draw or change widgets */
}                                // released, also on an early return
```

PanelsPP's widgets already lock; take the lock yourself only around calls to the system outside the library.

`examples/taskman` reads the tasks through the interface `TaskSystem`, so its model, which works out each task's share
of the processor, runs on a PC.

**Design lesson: keep shared things few.** Each shared object is a place where timing can break the program.

**Memory: stacks.** Every task has its own stack, fixed at start (the `stack` column of `apps.cfg`). The Task Manager
shows what is left.

**Coding standard rule.** A lock is an object (RAII), never a pair of calls.

**Practice: sustainable pace** (from Extreme Programming). Timing faults are found by a rested mind.

**Testing: the fake lock counts.** `FakeBackend` counts `lock` and `unlock` and notes an unbalanced pair.

## Follow along

Run `python build.py 20`.

## Exercises

1. Break the balance on purpose (call `backend.unlock()` alone) and check `unbalanced`.
2. Give your fake system two tasks with different run times and check `share()`.

## Solutions

[`solutions/ch20.cpp`](solutions/ch20.cpp).

## What can go wrong

- Waiting or sleeping while holding the lock: every window freezes.
