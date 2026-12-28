# 5. Semaphores, mutexes and priority inversion: in depth

[Back to chapter 5](../05-mutexes.md) | [Course index](../README.md)

This page is background and reference for advanced readers. You do not need it for the course.

Kernel behaviour was read from `queue.c` and `tasks.c` of FreeRTOS V11.3.1. A dagger (†) marks general knowledge or
history that was not checked here.

## Where the semaphore comes from†

Edsger Dijkstra introduced the semaphore in the 1960s, with two operations that he named P and V. A semaphore is a
counter that never falls below zero: P waits until it can subtract one, V adds one. Later work, among it the monitor
of Hoare and Brinch Hansen, tried to join the lock to the data that it protects. C has no monitors, so the connection
between a mutex and its data exists only in your head and your comments. Write it down.

## Four objects that look alike

| Object | Count | Owner | Priority inheritance | Use it for |
|---|---|---|---|---|
| Binary semaphore | 0 or 1 | none | no | "something happened" |
| Counting semaphore | 0 to a maximum | none | no | a pool of identical things, or counting events |
| Mutex | free or held | the taker | yes | protecting data |
| Recursive mutex | free or held, with a depth | the taker | yes | protecting data across nested calls |

A binary semaphore is created **empty**; the course's program gives it once to make it usable as a lock. A mutex is
created free.

All four are queues with items of 0 bytes. A mutex record also holds the holder's handle and, for the recursive
kind, a count, in fields that a data queue uses for pointers. A mutex took 66 bytes of heap in the course's build.

## Priority inversion

Some waiting is unavoidable: a high priority task must wait while a low priority task finishes its critical section.
That wait is bounded by the length of the section. The fault is the **unbounded** case, in which tasks of middle
priority, unconnected with the lock, run for as long as they like while the holder cannot.

```mermaid
sequenceDiagram
    participant H as High
    participant M as Medium
    participant L as Low
    L->>L: take mutex
    H->>L: wants mutex and blocks
    Note over L: Low now runs at High priority
    M-->>M: becomes ready but cannot run
    L->>H: give mutex
    Note over L: Low returns to its own priority
    H->>H: runs
```

The diagram shows inheritance at work: for the short time between the request and the release, the low priority task
counts as high priority, so the middle one cannot come between.

The best-known case is the Mars Pathfinder lander of 1997†. Its computer reset itself repeatedly on the surface. The
cause was an inversion around a mutex in the VxWorks system that had been created without inheritance: a medium
priority task kept the holder from running until a watchdog noticed that an important task had not finished in time.
The engineers reproduced the fault on Earth and switched inheritance on by changing a setting on the spacecraft.

## What FreeRTOS does, precisely

The kernel's inheritance is deliberately simple.

- When a task blocks on a mutex whose holder is less important, the holder's priority is raised to the waiter's.
- The holder returns to its own priority when it gives back the **last** mutex that it holds, not the particular one
  that caused the boost. A task holding two mutexes stays raised after giving one.
- If the waiter gives up because its block time expired, the holder is lowered again, to the priority of the most
  important task still waiting, but only when it holds exactly one mutex.
- Inheritance does not pass along a chain. If the holder is itself blocked on a second mutex, and is raised only
  then, the holder of that second mutex is not raised with it.

The theory offers stronger protocols. Under **priority ceiling**, each lock has a fixed priority equal to that of its
most important user, and the taker rises to it at once; this also prevents deadlock†. FreeRTOS does not implement it,
but you can get the effect by calling `vTaskPrioritySet` yourself, at the price of doing so without error.

## Deadlock

Coffman, Elphick and Shoshani (1971)† named four conditions that must all hold:

| Condition | Meaning | How to break it |
|---|---|---|
| Mutual exclusion | a resource has one holder | give the resource to one task and send it messages |
| Hold and wait | a task keeps one while asking for another | take everything at once, or release before asking |
| No preemption | nobody can take a resource away | use a finite block time and back off |
| Circular wait | A waits for B, B for A | always take locks in one fixed order |

The last row is the practical one. Number your mutexes and never take a lower number while holding a higher one.

A finite block time turns a silent deadlock into a reportable error. It is not a cure: after backing off you must give
back what you hold, or the other task still cannot proceed.

## The recursive mutex

`dwm_lock` uses one, so that a function that locks may call another function that locks. It counts takes and gives;
the mutex is free when they are equal. Use `xSemaphoreTakeRecursive` and `xSemaphoreGiveRecursive` on a recursive
mutex and only on it: the two families are not interchangeable.

Many engineers regard the need for recursion as a sign that it is unclear who holds the lock†. A common alternative is
a pair of functions: the public one takes the lock and calls the private one, which assumes it.

## Rules that the kernel does not enforce

The course's configuration does not define `configASSERT`, so these go unchecked:

- **Only the holder may give a mutex.** A give by another task succeeds and corrupts the holder's bookkeeping.
- **No mutex from an interrupt handler.** A handler has no priority to inherit. Use a semaphore or notification.
- **A deleted task does not release.** The mutex stays held for ever.
- **No mutex call while the scheduler is suspended** with a block time other than 0.

Define `configASSERT` during development. It catches several of these, at the price of a few bytes per check.

## What to hold, and for how long

The longest time for which any lower priority task holds a mutex is added to the worst response time of every more
important user of it. So copy the data out under the lock and work on the copy. In particular, avoid holding
`dwm_lock` around a long computation: the shell needs the same lock to draw.

## Further reading

- L. Sha, R. Rajkumar and J. P. Lehoczky, "Priority inheritance protocols: an approach to real-time
  synchronization", *IEEE Transactions on Computers*, 1990.†
- E. G. Coffman, M. J. Elphick and A. Shoshani, "System deadlocks", *Computing Surveys*, 1971.†
- Allen Downey, *The Little Book of Semaphores*.†
- `tasks.c`: `xTaskPriorityInherit`, `xTaskPriorityDisinherit`.

[Previous in depth](04-queues.md) | [Back to chapter 5](../05-mutexes.md) | [Next in depth](06-critical-sections.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
