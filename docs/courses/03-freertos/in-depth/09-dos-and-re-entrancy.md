# 9. Code that is not re-entrant, DOS included: in depth

[Back to chapter 9](../09-dos-and-re-entrancy.md) | [Course index](../README.md)

Welcome. DOS was written long before anybody asked it to serve two tasks at once. Here you can learn why that goes
wrong, how older resident programs coped, and how to choose a protection that fits your program.

The statements about FreeRTOS and Panels were checked in the sources. What the page says about the insides of DOS and
the BIOS is general knowledge, marked with [!].

## Three properties that are often confused

These words sound alike, and mixing them up leads to the wrong fix:

| Property | Means | Example |
|---|---|---|
| Re-entrant | may be entered again before it has finished | a function that uses only its arguments and locals |
| Thread-safe | may be used by several tasks at once | a function that takes a mutex around static data |
| Interrupt-safe | may be called from a handler | the kernel's `FromISR` functions |

A function is re-entrant when it keeps no modifiable static data, returns no pointer to such data, and calls only
re-entrant functions[!]. A mutex makes a function thread-safe, but it does not make it re-entrant: a handler that
interrupts the holder cannot wait for the mutex.

## Why DOS cannot be entered twice[!]

DOS was written for one program. On a call through interrupt 21h it saves the caller's stack pointer in a fixed place,
changes to one of a few internal stacks, and works with fixed buffers and tables. A second call overwrites the saved
pointer and reuses the same stack. The damage appears when the *first* caller resumes, so the symptom is far from the
cause: a corrupted directory or a crash minutes later.

Programs that stayed resident in memory (TSRs) met this problem before you did, and their tools show how DOS can tell
you that it is busy:

| Mechanism[!] | Purpose |
|---|---|
| InDOS flag (address from function 34h of interrupt 21h) | non-zero while DOS is executing a call |
| critical error flag, stored beside it | set while the critical error handler runs |
| interrupt 28h | DOS calls it while waiting for the keyboard: "some functions are safe now" |
| interrupts 8 and 9 | the hooks from which a TSR checked whether it could act |

A TSR could only *wait* until DOS was free. With a kernel you have a better option: you control who calls DOS.

## The BIOS and the libraries

BIOS services share state too: the video cursor, the disk controller and its data area[!]. The C library adds its own.
`printf` and `fopen` use shared stream structures, `malloc` a shared heap, `errno` is one variable unless the library
provides one per thread, and `strtok`, `localtime` and `rand` keep static data[!]. The kernel's `configUSE_POSIX_ERRNO`
switches its own variable `FreeRTOS_errno` with the task; it does not change what a C library does.

FreeRTOS's own `heap_3` shows the minimum: it suspends the scheduler around `malloc` and `free`. That protects only
calls made *through* it. A task that calls `malloc` directly is not covered.

## The protections compared

Every method costs something. Choose by asking which other work must go on while DOS is busy:

| Method | Interrupts served | Other tasks run | Weakness |
|---|---|---|---|
| Critical section | no | no | a disk call may take hundreds of milliseconds and may need interrupts |
| Suspend scheduler | yes | no | urgent tasks stall for the whole call |
| Mutex around every DOS user | yes | yes, if they do not need DOS | one forgotten call breaks it |
| One task owns DOS (gatekeeper) | yes | yes | more code; results come back by message |

With the scheduler suspended, the tick interrupt still runs and counts *pended* ticks, which are replayed on resume. No
time-out is lost, but every task that became due waits until then. On a floppy disk this is a long wait. Panels accepts
it in its File Manager and RetroLink for the sake of simplicity.

Note what suspension does not protect: an interrupt handler that calls DOS. No scheduler method helps there.

## The gatekeeper

```mermaid
sequenceDiagram
    participant C as Client task
    participant Q as Request queue
    participant G as File task
    C->>Q: request with reply handle
    Q->>G: receive request
    G->>G: call DOS
    G->>C: notify result
```

The diagram shows one task as the only caller of DOS. A request carries what to do and whom to tell; the client waits
for a notification or goes on with other work. Requests are served one at a time, in arrival order, so the order of
operations on a file is well defined. The file task can run at low priority, and a slow disk then delays only file
work. But see chapter 5: the file task is now a shared resource, and an important client waits for whatever is being
served.

The file task still shares the processor with tasks that pre-empt it *in the middle of a DOS call*. That is safe,
because a pre-empted call is resumed by the same task before anyone else enters DOS. It is safe only as long as the
rule "nobody else calls DOS" holds, screen output by `printf` included.

## The critical error handler

When a drive has no disk, DOS calls interrupt 24h, whose default handler prints "Abort, Retry, Fail?" and waits at the
keyboard[!]. In a multitasking program with a graphics screen that is a freeze. Panels installs a handler with
`_harderr` that answers "fail", so that the call simply returns an error. Do the same in any program that keeps its own
screen. Ctrl-Break is the other door to close, and Panels ignores it. A program that leaves without stopping the
scheduler leaves the timer interrupt pointing into memory that DOS will reuse.

That last remark applies to every program of this course: end through `vTaskEndScheduler`, never through `exit` from a
task. The course's fault hooks do call `exit`; after such a message, restart DOSBox.

## Screen output

Writing directly to video memory is re-entrant in the sense that nothing crashes, but two tasks still share the cursor
position and the picture. One owner for the screen (a view task, or a lock as with `dwm_lock`) is as much about correct
pictures as about safety.

## A checklist for a new library

Before you let two tasks call code that you did not write, ask:

1. Does its documentation say it is thread-safe? Silence means no.
2. Does any function return a pointer to the same buffer each time?
3. Is there an "initialize" or "select" call that changes global state for later calls?
4. Does it install interrupt handlers or call DOS internally?

## Your next step

Search your program for every call that reaches DOS, `printf` included, and note which task makes it. If more than one
name appears, pick a protection from the table above. Then go on to [design](10-design.md).

## Further reading

- Ray Duncan, *Advanced MS-DOS Programming*.[!]
- Andrew Schulman and others, *Undocumented DOS*.[!]
- Ralf Brown's Interrupt List, the usual reference for DOS and BIOS calls.[!]

[Previous in depth](08-memory.md) | [Back to chapter 9](../09-dos-and-re-entrancy.md) |
[Next in depth](10-design.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
