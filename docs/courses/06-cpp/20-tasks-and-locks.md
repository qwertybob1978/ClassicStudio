# 20. Tasks and locks under FreeRTOS

## Goal

At the end you know why the programs of the desktop can disturb each other, and how a lock prevents it.

## Words you need

- **Task**: a piece of a system that runs as if it had the computer to itself.
- **Switch**: the system stops one task and lets another run.
- **Lock**: a token that only one task can hold at a time.
- **Stack**: the memory a task uses for the local variables of its functions.

## Many programs at once

Each program of MS-DOS Panels is a FreeRTOS **task** ([course 3](../03-freertos/README.md)). The system can switch from
one task to another at any moment, also in the middle of your line of code. The library that draws the screen was not
made for two tasks at once. So a task takes the lock, draws, and gives the lock back:

```cpp
{
    pp::UiLock lock(backend);   // taken
    /* draw or change widgets */
}                                // released, also on an early return
```

`UiLock` takes the lock in its constructor and releases it in its destructor. This is RAII from chapter 7, and here you
see why it matters: a lock that is not released stops **every** window.

```mermaid
sequenceDiagram
    participant Clock
    participant Lock
    participant Editor
    Clock->>Lock: take
    Editor->>Lock: take
    Note over Editor: waits
    Clock->>Lock: give back
    Lock-->>Editor: now it is yours
```

PanelsPP's widgets take the lock themselves. Take it yourself only when you call the system directly. Hold it for as
short a time as you can, and never sleep while you hold it.

## Keep shared things few

Every object that two tasks use is a place where the timing can break your program. Such faults do not show every time,
so tests often miss them. It is better to share little than to lock much. Also, look for them when you are rested:
this is one reason why Extreme Programming asks for a **sustainable pace**, which means no long nights as a habit.

## Stacks

Each task gets its own stack with a fixed size, set in the `stack` column of `apps.cfg`. The Task Manager shows how much
is still free.

## Testing

`examples/taskman` reads the tasks through the interface `TaskSystem`, so its model runs on your PC. `FakeBackend`
counts `lock` and `unlock`, and notes a pair that does not match:

<!-- quote: docs/courses/06-cpp/solutions/ch20.cpp -->
```cpp
        pp::UiLock lock(backend);
        CHECK_EQ(backend.locks, 1);
    }
    CHECK_EQ(backend.locks, 0);
```

## Follow along

Run `python build.py 20`. You see `5 checks, 0 failed`.

## Exercises

1. **Unbalanced.** Call `backend.unlock()` on its own. *Check:* `backend.unbalanced` is `true`.
2. **Shares.** Give the fake system two tasks with different run times. *Check:* what `share()` says for each.

[`solutions/ch20.cpp`](solutions/ch20.cpp) and [notes](solutions/20-tasks-and-locks.md)

## Common mistakes

- Waiting or sleeping while you hold the lock: every window freezes.
- A lock as two separate calls. One early `return` and it stays locked.

**In depth:** [background and reference for advanced readers](in-depth/20-tasks-and-locks.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
