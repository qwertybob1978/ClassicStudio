# 7. Task notifications and software timers: in depth

[Back to chapter 7](../07-notifications-and-timers.md) | [Course index](../README.md)

Welcome. Notifications and software timers look small, and they save you memory and code when you use them well. Here
you can see what is inside each, where their limits are, and why a timer callback needs good manners.

The behaviour was read from `tasks.c` and `timers.c` of FreeRTOS V11.3.1, and the sizes were measured with the course's
build. The mark [!] shows what comes from general knowledge and was not checked against a source here.

## The notification inside the TCB

Each task has, for every notification index, a 32-bit **value** and one byte of **state**: not waiting, waiting, or
received. `configTASK_NOTIFICATION_ARRAY_ENTRIES` is 1 by default. A notification needs no object of its own, which
is why it costs no heap; a semaphore took a 66-byte allocation in the course's build. It is also faster, because the
sender knows the receiver: there is no queue to copy into and no waiting list to search. The FreeRTOS documentation
states that waking a task this way is 45 per cent faster than with a binary semaphore[!]; that was not measured here.

Sending means: change the value according to an action, mark it received, and, if the task was waiting, make it ready.

You choose what a notification does to the value, and that choice decides which object it can stand in for:

| Call or action | Effect on the value | Replaces |
|---|---|---|
| `xTaskNotifyGive` | add 1 | a counting or binary semaphore |
| `xTaskNotify` with `eSetBits` | OR the given bits in | a simple event group |
| `eIncrement` | add 1 | the same as `Give` |
| `eSetValueWithOverwrite` | write the value | a mailbox that keeps the newest |
| `eSetValueWithoutOverwrite` | write only if nothing is pending, else report failure | a queue of length 1 |
| `eNoAction` | leave it | a bare wake-up |

`ulTaskNotifyTake` is the receiver for counting: with `pdTRUE` it clears the value and returns the old count, with
`pdFALSE` it subtracts one. `xTaskNotifyWait` is the receiver for bits, and can clear chosen bits on entry and exit.

## The limits

A notification is cheap because it does less. Check these before you choose one instead of a semaphore or queue:

- Exactly one receiver, and it must be known by its handle.
- The sender cannot block: there is nothing to be full.
- A task can wait for **one** index at a time, and not for a notification and a queue together.
- The default single index is shared by everyone who notifies the task. A library that uses notifications and your own
  code can steal each other's wake-ups. Give a task one purpose for its notification and write it down.

A wake-up can be stale: a notification left over from earlier work makes the next wait return at once. Where that
matters, wait in a loop and check the real condition.

## How software timers work

A software timer is a record with a period, a callback and a flag for auto-reload. It has no hardware of its own. One
task, the **timer service task** (also called the daemon), sleeps until the earliest timer is due.

```mermaid
sequenceDiagram
    participant A as Your task
    participant Q as Command queue
    participant D as Timer task
    A->>Q: xTimerStart
    Q->>D: command wakes the daemon
    D->>D: insert timer by expiry time
    D->>D: sleep until the earliest expiry
    D->>D: run the callback
```

The diagram shows that starting a timer only *posts a request*. Stop, reset and change-period work the same way. The
timer list belongs to the daemon alone, so it needs no lock.

The daemon keeps two sorted lists, one for expiry times before and one for times after the wrap of the tick count, in
the same way as the delayed task lists.

## Consequences of the design

Because a task runs your callbacks, a few things follow. If you know them, timers will not surprise you.

**The period counts from the command.** The command records the tick count at the moment of the call. If the daemon is
late in reading it, the expiry does not move. A timer started before the scheduler runs counts from tick 0.

**Auto-reload does not drift, and catches up.** The next expiry is computed from the previous expiry, not from the time
the callback ran. If the daemon was held up for several periods, it calls the callback once for each of them.

**The queue can be full.** Its length is `configTIMER_QUEUE_LENGTH`, 4 in the course. The last argument of
`xTimerStart` is how long to wait for room. Check the result. Inside a callback that argument must be 0: the daemon
would be waiting for itself to empty the queue.

**Priority decides punctuality.** With `configTIMER_TASK_PRIORITY` above the caller's, `xTimerStart` switches to the
daemon at once. Below the busy tasks, callbacks run when the processor is free, however late that is.

**All callbacks share one stack**, `configTIMER_TASK_STACK_DEPTH`. It must suit the hungriest one. `printf` needs a
good deal of stack and takes a long time on the screen, which holds up every other timer: that is the risk in chapter
7's program.

**Stop is not instantaneous.** A callback may already be running, or due before the stop command is read. Do not free
the data a callback uses immediately after `xTimerStop`. `xTimerDelete` is a command too.

One callback may serve many timers: `pvTimerGetTimerID` returns a pointer that you gave at creation.

## Cost

In the course's build a timer took 42 bytes of heap. The timer service itself costs a task (TCB and 1024 bytes of
stack) and a queue. With one or two periodic jobs that is often more than it saves, which is why Panels switches timers
off and lets the shell's loop do the work.

So which should you use? Start from what you need:

| Need | Reasonable choice |
|---|---|
| a time-out on a wait | the block time of the call itself |
| regular work of one kind | a task with `vTaskDelayUntil` |
| many small, short, occasional actions | software timers |
| precise or very fast timing | a hardware timer and its interrupt |

## Deferred work from interrupts

`xTimerPendFunctionCallFromISR` asks the daemon to call a function on behalf of an interrupt handler, when
`INCLUDE_xTimerPendFunctionCall` is 1. It is a general "do this later, in a task" service. It shares the daemon's
priority and queue with the timers, and the same remark about switching from a handler under this port applies as in
chapter 6.

## Your next step

In chapter 7's program, let the one-shot callback send a notification instead of calling `printf`, and let a task do
the printing. Then explain to yourself why that is safer. After that, go on to [memory](08-memory.md).

## Further reading

- `timers.c`: `prvTimerTask`, `prvProcessReceivedCommands`, `prvReloadTimer`.
- George Varghese and Anthony Lauck on "timing wheels" (1987), for how larger systems manage very many timers.[!]

[Previous in depth](06-critical-sections.md) | [Back to chapter 7](../07-notifications-and-timers.md) |
[Next in depth](08-memory.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
