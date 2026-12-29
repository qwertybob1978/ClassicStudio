# 4. Queues: in depth

[Back to chapter 4](../04-queues.md) | [Course index](../README.md)

Welcome. Queues are the tool you will reach for most often, so it pays to know them well. Here you can see how one is
built, why it copies your data, what really happens when it is full or empty, and how to choose its length and block
time.

The behaviour was read from `queue.c` and `tasks.c` of FreeRTOS V11.3.1, and the sizes were measured with the course's
build. The mark [!] shows what comes from general knowledge and was not checked against a source here.

## The structure of a queue

One allocation holds the queue's record and, directly behind it, the storage for the items. Each part of the record is
there to answer a question that the kernel meets at every send and receive:

| Part | Purpose |
|---|---|
| read and write pointers | the storage is used as a ring |
| number of messages, length, item size | the bookkeeping |
| list of tasks waiting to send | tasks blocked because the queue is full |
| list of tasks waiting to receive | tasks blocked because it is empty |
| two lock counters | used when an interrupt meets a task that is in the middle of blocking |

With the course settings the record is 60 bytes. A queue of 3 items of 7 bytes took 88 bytes of heap: 60 + 21, plus a
6-byte block header, rounded up to an even number.

## Why copying

A queue copies the item into its storage with `memcpy` and copies it out again. This costs time, and it buys three
things:

- The sender may reuse or destroy its variable at once.
- The queue owns the data while it is under way; nobody else can change it.
- There is no question of who frees what.

The copy takes place **inside a critical section**, that is, with interrupts off. A queue of 200-byte items on an 8088
therefore delays every interrupt by the time of a 200-byte copy. For large data, send a far pointer (4 bytes) and agree
who owns the buffer: usually the receiver owns it from the moment the send succeeds, and nobody else may touch it.

## What `xQueueSend` does

You might imagine that a full queue simply holds your task until there is room. The truth is a little different: the
send function is a loop.

```mermaid
flowchart TD
    A[Enter critical section] --> B{Room in the queue?}
    B -- yes --> C[Copy the item in]
    C --> D[Wake the first waiting receiver]
    D --> E[Return pass]
    B -- no --> F{Block time left?}
    F -- no --> G[Return queue full]
    F -- yes --> H[Join the list of waiting senders]
    H --> I[Sleep, then try again]
    I --> A
```

The diagram shows that a blocked sender does not get its item placed for it. It is only woken, and then competes again.
If a higher priority task has filled the slot in the meantime, it goes back to sleep for the **remaining** time. The
same holds for receivers: being woken is a hint, not a gift.

Between the critical section and the sleep the kernel suspends the scheduler and *locks* the queue. Interrupts stay on
during that stretch. An interrupt handler that uses the queue then only raises a counter, and `prvUnlockQueue` wakes
the right tasks afterwards. This is how the kernel keeps its interrupts-off times short.

## Who is woken first

Both waiting lists are sorted by priority. The most important waiter is woken first; among equals, the one that has
waited longest. There is no other fairness. A high priority consumer that asks again at once can keep a low priority
consumer waiting for ever. That is intended.

When a queue call wakes a task that is more important than the caller, the caller is pre-empted **inside** that call.
You can see it in chapter 4's program: when the consumer takes the first key, the waiting producer wakes and runs at
once, so `close sent` appears before `got key 1`.

## The block time is a design decision

Every blocking call asks you the same question: how long are you prepared to wait, and what will you do if nothing
comes?

| Block time | Meaning | Fits |
|---|---|---|
| 0 | try once | a producer that must not stall, such as a shell that posts events |
| finite | give up and report | almost everything that talks to hardware or another program |
| `portMAX_DELAY` | wait for ever | a worker with nothing else to do |

Waiting for ever in two places at once is the start of a deadlock. If task A blocks sending to B's full queue while B
blocks sending to A's full queue, neither will receive again. Queues can deadlock just as locks can.

For an interrupt-like producer that must not wait, decide what is lost when the queue is full: the newest item (ignore
the failed send), the oldest (receive one and send again), or all but the last. For the last, `xQueueOverwrite` on a
queue of length 1 gives a "mailbox" that always holds the newest value. `xQueuePeek` reads without removing.

## The length

A queue is a buffer against **bursts**, not against a consumer that is too slow. If items arrive on average faster
than they are processed, every length overflows in the end. For a burst, the length is the number of items that can
arrive while the consumer is delayed at its worst. Panels gives each window a queue of 12 events.

## One mechanism, several objects

Semaphores and mutexes are queues with an item size of 0: only the message count matters. That is why `queue.c` holds
them all, and why `xSemaphoreGive` returns "failed" on a semaphore that is already available: the queue is full.

## Related objects that this course does not build

You may meet these in other projects, and it helps to know what problem each one solves:

| Object | What it adds | Note |
|---|---|---|
| Queue set | wait on several queues and semaphores at once | needs `configUSE_QUEUE_SETS` |
| Stream buffer | a byte stream from one writer to one reader | `stream_buffer.c`, built on notifications |
| Message buffer | the same, with a length before each message | also one writer, one reader |
| Event group | wait for any or all of a set of bits | `event_groups.c` |

The course's `build.bat` compiles neither `stream_buffer.c` nor `event_groups.c`. The single-writer, single-reader rule
of stream buffers is not checked for you.

Often a better alternative to a queue set is a single queue whose items carry a type field, as `DwmEvent` does.

## From an interrupt handler

`xQueueSendFromISR` never blocks. It reports through a flag that a more important task has been woken, so that the
handler can request a switch before it returns. The DOS port defines no `portYIELD_FROM_ISR` macro, so there is no
ready-made way to do that last step. Without it the woken task runs at the next tick or blocking call. This path was
not tested here.

## Pitfalls

Most queue faults are quiet ones, so look for these when data seems to go missing or change:

- A wrong item size. `xQueueCreate(8, sizeof(Event *))` and `sizeof(Event)` differ in one character, and the kernel
  cannot notice.
- Sending a pointer to a buffer and then writing to the buffer again.
- Deleting a queue while tasks wait on it. Deletion does not end their wait, and they later touch freed memory.
- Using `uxQueueMessagesWaiting` to decide whether a send will succeed. The answer may be old before you act on it;
  call the send and test its result.

## Your next step

Look at one queue in a program of yours and write down what you lose when it is full. If the answer is "I don't know",
you have just found something worth fixing. Then continue with [mutexes and priority inversion](05-mutexes.md).

## Further reading

- `queue.c`: `xQueueGenericSend`, `xQueueReceive`, `prvUnlockQueue`.
- C. A. R. Hoare, *Communicating Sequential Processes*: the theory of programs that share nothing and send
  messages.[!]

[Previous in depth](03-time.md) | [Back to chapter 4](../04-queues.md) | [Next in depth](05-mutexes.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
