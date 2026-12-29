# 10. Designing a multitasking program: in depth

[Back to chapter 10](../10-design.md) | [Course index](../README.md)

Welcome. Good design makes most of the faults in the earlier chapters impossible. Here you can learn a way to find your
tasks, a method to check that they will meet their deadlines, and some patterns that others have found useful.

The statements about Panels were checked in its sources, and the worked numbers were computed for this page. The
scheduling theory is from the sources named in the text; the mark [!] shows what was not checked against them.

## Start from events and deadlines

It is tempting to make one task for each feature. Try this instead: list what can happen, how often at most, and how
soon the answer is due. Then estimate the longest processor time for each. Your tasks come out of that table. For
example, for a small terminal program (the figures are invented to show the method):

| Event or job | Shortest interval (T) | Deadline (D) | Longest run (C) |
|---|---|---|---|
| a byte arrives | 1 ms | 1 ms | very short: store it |
| a key is pressed | 50 ms | 100 ms | 5 ms |
| the screen is redrawn | 200 ms | 200 ms | 40 ms |

Activities with the same rate and urgency can share one task. Separate them when one may block or take long while the
other must not wait.

## Rate monotonic scheduling

Which task should get the higher priority? Many people answer "the most important one". There is a better rule.

Liu and Layland (1973)[!] studied independent periodic tasks on one processor, with the deadline equal to the period and
free pre-emption. Among fixed priority rules the best is **rate monotonic**: the shorter the period, the higher the
priority. Importance plays no part. A vital job that runs once a minute gets a low priority, and still meets its
deadline if the set is schedulable.

The processor **utilization** is U = C1/T1 + C2/T2 + ... . All deadlines are met if U is at most n(2^(1/n) - 1):

| Tasks | Bound |
|---|---|
| 1 | 100 % |
| 2 | 82.8 % |
| 3 | 78.0 % |
| 4 | 75.7 % |
| very many | 69.3 % (the natural logarithm of 2) |

The test is *sufficient, not necessary*. Above the bound a set may still be fine; above 100 % it cannot be. If each
period divides the next longer one, up to 100 % is schedulable.

## Response time analysis

If the simple test cannot decide, you can calculate. A sharper method (Joseph and Pandya, 1986[!]) computes the worst
response R of a task: its own time C, plus one run of each more important task for every time that task is released
during R.

R = C + sum over more important tasks j of ceiling(R / Tj) * Cj

Solve it by repetition, starting with R = C. Example, in ticks:

| Task | C | T = D | Priority |
|---|---|---|---|
| A | 1 | 4 | highest |
| B | 2 | 6 | middle |
| C | 3 | 12 | lowest |

U = 0.25 + 0.33 + 0.25 = 0.83, above the bound of 78 %, so the simple test says nothing.

- A: R = 1.
- B: 2 + 1 (one A) = 3. Another step gives 3 again. 3 <= 6.
- C: 3, then 3+1+2 = 6, then 3+2+2 = 7, then 3+2+4 = 9, then 3+3+4 = 10, then 10. 10 <= 12.

The set is schedulable. For a real program, add a **blocking term** B to the right-hand side, R = C + B + sum: the
longest time a less important task can hold you up with a lock or a critical section. Add the cost of context switches
to each C, and treat the tick interrupt as one more task of the highest priority.

The analysis is only as good as the C values. A `printf` or a disk access inside a task makes them large and
uncertain.

## Sharing or sending

This choice shapes the whole program, so weigh it on purpose:

| Shared data with a lock | Messages to an owner |
|---|---|
| no copying, immediate | one copy each way |
| every user must remember the lock | no other task can even name the owner's local data |
| deadlock possible with two locks | deadlock possible with full queues and waiting senders |
| hard to test one user alone | a task can be tested by feeding its queue |

Prefer messages between tasks of different concerns, and a lock for a small structure that is read often.

## Recurring patterns

You do not have to invent everything. These shapes turn up again and again:

- **Gatekeeper:** one task owns a device (chapter 9).
- **Deferred handler:** the interrupt takes the data, a task does the work.
- **Pipeline:** stages connected by queues. A slow stage fills the queue before it, which slows the stages upstream if
  they wait. That is useful flow control, if intended.
- **Active object:** a task with one queue and private state, handling one event to completion. A Panels program is
  one.
- **Supervisor:** a task that notices another has stopped answering and acts, as the shell does with a program that
  ignores "close".

```mermaid
flowchart LR
    K[Keyboard and mouse] --> S[Shell task]
    S -- event queue --> P1[Program A]
    S -- event queue --> P2[Program B]
    P1 -- lock and draw --> L[LVGL objects]
    P2 -- lock and draw --> L
    S -- renders --> L
    L --> V[Screen]
```

The diagram shows the Panels design: messages from the shell to the programs, and a lock around the one structure that
both sides use.

## What the design of the shell trades

All programs have the same priority, so a busy one takes the processor from another for one time slice at a time, and
no program is "more real-time" than the rest. The shell, above them, stays responsive but must not do long work itself,
or all programs stall. It posts events with block time 0: a stuck program loses events instead of freezing the desktop.
A "close" goes to the front of the queue, and the shell also remembers it in a flag, so that it survives a full queue.

## Questions for a design review

Ask these before you write the code, when a change still costs only a line on paper:

1. For each shared object: who owns it, or what protects it?
2. For each blocking call: what wakes it, and what happens if nothing does?
3. Can any two tasks wait for each other?
4. What happens when each queue is full?
5. Which task does the least important work, and what happens if it never runs?
6. How does the program end, with every file closed and every vector restored?

## Your next step

Make the event table for a program you would like to write, and add up its utilization. Draw the tasks and queues, then
ask the six questions above. After that, continue with [measuring](11-measuring.md), to find out whether your C values
were right.

## Further reading

- C. L. Liu and J. W. Layland, "Scheduling algorithms for multiprogramming in a hard-real-time environment",
  *Journal of the ACM*, 1973.[!]
- M. Joseph and P. Pandya, "Finding response times in a real-time system", *The Computer Journal*, 1986.[!]
- Alan Burns and Andy Wellings, *Real-Time Systems and Programming Languages*.[!]
- David Parnas, "On the criteria to be used in decomposing systems into modules", *Communications of the ACM*, 1972.[!]

[Previous in depth](09-dos-and-re-entrancy.md) | [Back to chapter 10](../10-design.md) |
[Next in depth](11-measuring.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
