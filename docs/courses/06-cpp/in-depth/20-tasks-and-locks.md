# 20. Tasks and locks: in depth

[Back to the chapter](../20-tasks-and-locks.md)

Welcome! With several tasks, faults can appear once in a hundred runs. Knowing the classic traps is your best defence,
and here they are.

## The FreeRTOS model

Each task has a priority and its own stack. The scheduler runs the highest-priority task that is ready; tasks of equal
priority may share time on each **tick**, when so configured. Tasks communicate through **queues**, and are synchronized
with **semaphores**, **mutexes** and task notifications. [Course 3](../../03-freertos/README.md) treats these fully.

## Mutex or binary semaphore

A **mutex** has an owner: the task that took it must give it back, and FreeRTOS raises the owner's priority while a more
important task waits (**priority inheritance**). A binary semaphore has no owner and serves signalling.

## Priority inversion

A low-priority task holds a lock; a high-priority task waits for it; a medium-priority task, needing no lock, keeps the
low one from running. The high task is thereby held up by the medium one. The best-known case occurred on the Mars
Pathfinder lander in 1997.

```mermaid
sequenceDiagram
    participant L as Low
    participant M as Medium
    participant H as High
    L->>L: take the lock
    H->>H: wait for the lock
    M->>M: runs, so Low cannot
```

## Deadlock

Coffman and others (1971) named four conditions that must all hold: mutual exclusion, holding one resource while waiting
for another, no forced release, and a circular wait. Breaking any one prevents deadlock; the usual method is to take locks
in one fixed order.

## Guards

`pp::UiLock` is a scoped lock: constructor takes, destructor gives. It is not copyable. Never block for long while a guard
lives, and keep destructors free of waiting.

## Shared data without locks

Do not assume that reading or writing a variable is indivisible: on a 16-bit processor a 32-bit value takes two
operations, and a task switch can fall between them. `volatile` does not make an operation atomic.

## Your next step

Write down every lock in your program and the order in which you take them. If you keep one order everywhere, one whole
kind of fault is gone. [Course 3](../../03-freertos/README.md) is waiting when you want more.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
