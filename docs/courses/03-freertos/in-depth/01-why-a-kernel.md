# 1. Why a real-time kernel: in depth

[Back to chapter 1](../01-why-a-kernel.md) | [Course index](../README.md)

Welcome. You have built your first program with two tasks, and perhaps you now wonder what you have really taken on.
This page answers that: what "real time" means, when a kernel is worth its price, where FreeRTOS comes from, and what
happens when you start and stop it. You do not need any of it for the course, so read it at your own pace.

What it says about the kernel was checked against the FreeRTOS source V11.3.1 and the files of this repository. The
mark [!] shows what comes from general knowledge and was not checked against a source here.

## What "real time" commits you to

A real-time requirement has two parts: an event and a deadline. The result must be correct *and* delivered before the
deadline. Why does that matter so much? Because a program that is fast on average can still be late once, and once may
be one time too many. So you design for the worst case, and average speed tells you very little. It helps to ask how bad
a late answer would be for you:

| Class | A missed deadline means[!] | Typical example[!] |
|---|---|---|
| Hard | the system has failed | airbag control, engine timing |
| Firm | the late result is worthless, but one miss is survivable | a dropped video frame |
| Soft | quality falls gradually | a user interface that reacts slowly |

A kernel does not make a program real-time. It gives you a scheduling rule that is simple enough to reason about. The
reasoning (chapter 10) is still your task. A kernel also cannot repair a platform whose longest delay is unknown, and a
PC running DOS has several such delays: BIOS disk services, the critical error prompt, and on later machines the system
management mode of the processor[!].

## Four ways to structure an embedded program

A kernel is one choice among several. Compare them before you pay for it: each row further down buys you a better
worst-case response and asks for more care in return.

| Structure | How work is chosen | Worst-case response | Cost |
|---|---|---|---|
| Super loop | one `for (;;)` visits everything | the sum of all pieces | none |
| Super loop with interrupts | urgent parts run in handlers | short for handlers, long for the rest | shared variables |
| Cooperative scheduler | each activity returns or yields | the longest single step | one stack per task, if tasks keep their place |
| Pre-emptive kernel | the highest ready priority runs | blocking and interference only | stacks, locks, context switches |

The second structure is very common in small firmware[!], and it is often the right answer. A kernel pays off when
one piece of work is long, another is urgent, and cutting the long one into steps by hand would distort it. Note that
the price of pre-emption is not the switching time. It is that every piece of shared data now needs an argument why it
is safe.

## A short history

Knowing where the ideas come from helps you to search for them: many of the words you meet here are older than the PC.

- Multiprogramming began on large computers around 1960[!]. Edsger Dijkstra's THE operating system showed how to build
  a system from cooperating sequential processes, using his semaphore[!].
- Commercial real-time kernels for microprocessors followed in the 1980s; VxWorks, QNX and pSOS are well-known names[!].
- FreeRTOS was written by Richard Barry and first released around 2003. Its aim was a small kernel in plain C that
  could be moved to many microcontrollers.
- For many years it carried a modified GPL licence. Amazon announced in 2017 that it had taken over stewardship,
  and from version 10 the kernel has been under the MIT licence[!]. The source used here carries that licence.

## What the kernel is, file by file

The course's `build.bat` compiles eight C files besides your program. That list is a fair picture of the whole kernel.

| File | Job |
|---|---|
| `tasks.c` | tasks, scheduler, tick, delays, notifications, priority inheritance |
| `queue.c` | queues, and with them semaphores and mutexes |
| `list.c` | the doubly linked list on which all of the above stand |
| `timers.c` | software timers and the timer task |
| `heap_4.c` | memory allocation |
| `port.c`, `portcomn.c` | the processor-specific part |
| `hooks.c` | the course's reactions to faults |

Why is that list worth a look? Because it is short enough for you to read. The kernel is a library, not an operating
system. It has no files, no drivers and no memory protection. Under DOS this is visible: DOS keeps providing the files,
and FreeRTOS only borrows the timer interrupt and runs several stacks.

```mermaid
flowchart TD
    A[Your tasks] --> K[Kernel: tasks, queues, timers]
    K --> P[Port: context switch and tick]
    A --> D[DOS and BIOS services]
    P --> H[PC hardware: timer, interrupt controller]
    D --> H
```

The diagram shows that your tasks call both the kernel and DOS, and that DOS knows nothing about the kernel. This is
the root of chapter 9.

## Starting and stopping the scheduler

`vTaskStartScheduler` does, in order: it creates the idle task, creates the timer task when timers are enabled,
switches interrupts off, and calls the port. The port saves the old interrupt vectors, reprograms the timer, records
the current processor state with `setjmp`, and jumps into the first task.

`vTaskEndScheduler` deletes the timer and idle tasks, frees the tasks that were waiting to be cleaned up, and lets the
port `longjmp` back. To you it looks as if `vTaskStartScheduler` has simply returned. Two consequences are easy to
miss, and both can leave your DOS session in a poor state:

- Tasks that you did not delete are not tidied up. Their memory stays in the kernel heap, and whatever they held open
  stays open.
- Do not expect this elsewhere. Many ports for microcontrollers, the Cortex-M3 one among them, cannot end the
  scheduler at all, because there is nothing to return to. The DOS port can, and that is why your program gets back to
  the prompt.

## A measured warning about the tick rate

Here is a true story from the making of this course. It shows why you should measure even the things you have written
down yourself.

The course configures 36 ticks per second. It once asked for 18, and that did not work. The unmodified DOS port
computes the timer divisor as `1193180 / configTICK_RATE_HZ` and writes it as two bytes. For 18 Hz the quotient is
66287, which does not fit in 16 bits. The hardware receives 66287 - 65536 = 751, so the timer runs at about 1589 Hz.

This was measured on 28 December 2026 with the course's own `build.bat`, then set to 18 Hz, in DOSBox 0.74: a delay of
18000 ticks took roughly twelve seconds, not the thousand seconds that 18 Hz would give. The PC's clock count advanced
by 18000 in the same interval, so the DOS time of day runs far too fast while such a program runs.

What this shows:

- Everything stated *in ticks* stays correct at any rate: orders of execution, tick differences, the outputs.
- Statements that convert ticks to seconds need a rate that the hardware can really produce.
- Any rate of 19 Hz or more gives a divisor that fits. The course and the DOS runtime of the IDE now use 36 Hz. The
  port then calls the DOS clock handler on every second tick, 18 times a second, so the DOS clock loses about
  1.1 per cent while a program runs (arithmetic, not measured).

The lesson is general: a tick rate is a hardware setting, and a setting that was never measured is a guess. Chapter 12's
page shows the code.

## Pitfalls

These are easy traps to fall into when a kernel is new to you:

- Treating priorities as a tool for speed. A priority decides order, never duration.
- Adding a kernel to hide a design that has no clear events and deadlines.
- Measuring in an emulator and claiming the figure for real hardware. DOSBox executes a chosen number of instructions
  per millisecond; a real 8088 does not.

## Your next step

Take a program you know well and write down its events and how soon each needs an answer. If one long job and one urgent
job appear in your list, you have found a case where a kernel may help. Then go on to
[tasks, states and priorities](02-tasks.md) to see how the kernel keeps track of them.

## Further reading

- Richard Barry, *Mastering the FreeRTOS Real Time Kernel*, and the FreeRTOS reference manual, at
  [freertos.org](https://www.freertos.org).
- Jane W. S. Liu, *Real-Time Systems*.[!]
- E. W. Dijkstra, "The structure of the THE multiprogramming system", *Communications of the ACM*, 1968.[!]
- In this repository: [dos-multitasking.md](../../../dos-multitasking.md).

[Back to chapter 1](../01-why-a-kernel.md) | [Course index](../README.md) | [Next in depth](02-tasks.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
