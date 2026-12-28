# 13. Final project: a new Panels program: in depth

[Back to chapter 13](../13-final-project.md) | [Course index](../README.md)

Welcome, and well done for getting this far. Here you can see what the desktop does around your program, what each event
means, where time and memory can catch you out, and how to turn an exercise into something you would be glad to give to
someone else.

This page was written from `dwm.h`, `dwm_shell.c` and the desktop's `FreeRTOSConfig.h` in `platforms/dos/desktop`.

## The life of a program

```mermaid
sequenceDiagram
    participant S as Shell
    participant T as Program task
    S->>T: xTaskCreate with the app stack size
    T->>T: open program memory
    T->>S: dwm_open makes window and queue
    S->>T: events
    S->>T: close event
    T->>T: return from the entry function
    T->>T: destroy window, free memory, delete itself
```

The diagram shows one run from start to end. Your function is not the task function itself. The shell starts
`program_task`, which stores a pointer to the program's *slot* in the task's thread local storage, opens its memory,
calls your function and finally calls `dwm_exit`. That slot pointer is how `dwm_open` and `dwm_alloc` know who is
calling.

The task deletes itself, so its stack is freed by the **idle task**. A program that keeps the processor busy therefore
delays the release of memory of programs that have ended.

## The events

Your whole program is a reaction to these, so it is worth knowing each one:

| Event | `code` | `x`, `y` |
|---|---|---|
| `DWM_EV_NONE` | | the wait expired |
| `DWM_EV_KEY` | a character, or 256 plus the scan code of an extended key | |
| `DWM_EV_CLICK` | 1 left, 2 right | position in the client area |
| `DWM_EV_COMMAND` | the id of your button | |
| `DWM_EV_RESIZE` | | new width and height |
| `DWM_EV_CLOSE` | | leave now |

Each window has a queue of 12 events, and the shell never waits for room. A slow program loses keys and clicks. "Close"
is safe: besides being sent to the front of the queue it sets a flag, and from then on `dwm_wait` answers "close" on
every call, so that nested loops all come to an end. (`dwm_close_refuse` clears the flag, for a program that must ask a
question first.)

If a program has not returned within three seconds, the shell deletes its task. Its window and program memory are
released, but anything else it holds is not: an open file stays open, a sound keeps its settings. If you must ask
"Save changes?", call `dwm_close_refuse` first.

## Waiting and time

`dwm_wait(window, &event, milliseconds)` rounds the time **up** to ticks: at 72 Hz, 200 ms is 15 ticks. A negative
value waits for ever. The result is held in 16 bits, so waits longer than about 910 seconds wrap around; use a loop.

The counter of chapter 13 advances `last` by exactly 72 ticks per second shown, rather than copying the current time.
Errors therefore do not add up, and if the program was delayed it catches up one second per turn of the loop. Note that
the loop only looks at the clock when `dwm_wait` returns: a stream of events makes it look more often, never less.

## The lock

Every call that creates or changes widgets must be between `dwm_lock` and `dwm_unlock`. The lock is one recursive
mutex for the whole library, so:

- hold it only around drawing, never around `dwm_wait` or a calculation;
- when the shell (priority 2) has to wait for the lock that your program holds, your program inherits priority 2
  until it gives the lock back;
- a forgotten `dwm_unlock` on an error path freezes the desktop.

## Memory and stack

The `apps.cfg` line sets the stack in 16-bit words; 1024 words are 2 KB. The frame saved at a switch, interrupts and
LVGL's own call chains come out of it. Check the Task Manager after using every function of your program, including
errors and resizing. The names of tasks are limited to 11 characters because `configMAX_TASK_NAME_LEN` is 12.

`dwm_alloc` memory is released when the program ends. With expanded memory it is visible only while your task runs, so
never give such a pointer to another task or an interrupt handler. Static variables live as long as the desktop: reset
them at entry, as the chapter says. The desktop runs one copy of each program: starting it again brings its window to
the front.

## From exercise to product

A program that works on your desk is a good start. These questions find what a new user will find:

| Concern | Question |
|---|---|
| Requirements | can each sentence be checked by a test? |
| Errors | what does the user see when `dwm_open` or `dwm_alloc` returns nothing? |
| Displays | does the window fit 640 x 200 CGA as well as 720 x 348 Hercules? |
| Input | can everything be done with the keyboard alone? |
| Time | does it behave across midnight and across the tick wrap? |
| Ending | close while busy, quit the desktop with the program open |

Keep the logic (the counting, the rules) in functions that know nothing about `dwm.h`, and you can test them on your
PC, as course 5 explains. The window code then only turns events into calls and results into text.

```mermaid
flowchart LR
    E[Events from dwm_wait] --> W[Window code]
    W --> M[Model: plain C, testable]
    M --> W
    W --> D[Widgets, under the lock]
```

The diagram shows the split: only the window code knows both the desktop and the model.

## When it goes wrong

It will, sometimes, and that is normal. Start your search here:

| Symptom | First suspects |
|---|---|
| the desktop freezes | a lock not released, a busy loop, a wait with the scheduler suspended |
| "stack overflow in task" | a large local array, deep calls; raise the stack in `apps.cfg` |
| the program does not start | not enough memory, or no free task or window slot |
| garbage after a second start | static variables not reset |
| the window stays after "close" | the loop does not test `DWM_EV_CLOSE` |

## Your next step

Add one feature of your own to the counter, write down its test before its code, and try it on two displays. You now
have the tools to design, build and check a multitasking program. [Course 5](../../05-requirements-testing/README.md)
is a good next step.

## Further reading

- [dos-multitasking.md](../../../dos-multitasking.md): the design and limits of the desktop.
- `platforms/dos/desktop/apps`: the other programs, from small to large.
- [Course 5](../../05-requirements-testing/README.md): requirements and tests.

[Previous in depth](12-porting.md) | [Back to chapter 13](../13-final-project.md) | [Course index](../README.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
