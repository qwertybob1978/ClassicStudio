# 2. Tasks, states and priorities: in depth

[Back to chapter 2](../02-tasks.md) | [Course index](../README.md)

Welcome. You have seen the four states of a task and the rule "the highest ready priority runs". Here you can look
behind that rule: what a task is made of, how the kernel finds the next one, and what really happens when you delete
one. Knowing this makes many puzzling behaviours easy to predict.

The kernel behaviour was read from the FreeRTOS source V11.3.1, and the sizes were measured with the course's build.
The mark [!] shows what comes from general knowledge and was not checked against a source here.

## A task is two blocks of memory

A task consists of a **stack** and a **task control block** (TCB). Nothing else. The function that you pass to
`xTaskCreate` is ordinary code, and two tasks may run the same function, each with its own local variables.

The TCB is the kernel's notebook about your task. You never write in it yourself, but these entries explain what the
kernel can and cannot do for you:

| Field | Meaning |
|---|---|
| `pxTopOfStack` | the saved stack pointer; it must be the first member, because the port writes it from assembler |
| `xStateListItem` | the link that places the task in the ready, delayed or suspended list |
| `xEventListItem` | a second link, used while the task waits for a queue or semaphore |
| `uxPriority` | the priority in force now |
| `uxBasePriority`, `uxMutexesHeld` | the priority you gave it, and the number of mutexes it holds (chapter 5) |
| `pxStack` | the lowest address of the stack |
| `pcTaskName` | the name, at most `configMAX_TASK_NAME_LEN` bytes including the end |
| `ulNotifiedValue`, `ucNotifyState` | the notification (chapter 7) |

Why count the bytes? Because on a PC with little memory, the number of tasks you can afford is a real design limit.
With the course's settings the TCB is 68 bytes. A task with the minimal stack of 512 words therefore takes
68 + 1024 bytes, plus a 6-byte header for each of the two allocations: 1104 bytes. That is why chapter 8's program
shows 22890 bytes free after creating one such task: 23994 usable bytes, less 1104.

## The state is the list you are in

The kernel does not store a "state" variable. It keeps lists, and a task's state follows from which list holds its
`xStateListItem`. This saves a field and, more importantly, means that the two can never disagree.

| List | State that `eTaskGetState` reports |
|---|---|
| one of `pxReadyTasksLists[priority]` | ready, or running for the current task |
| one of the two delayed lists | blocked |
| `xSuspendedTaskList`, waiting for no event | suspended |
| `xSuspendedTaskList`, waiting for an event without a time limit | blocked |
| `xTasksWaitingTermination` | deleted |

The fourth row surprises people. A task that waits with `portMAX_DELAY` for a queue needs no wake-up time, so the
kernel parks it in the suspended list. It is still reported as blocked, because `eTaskGetState` looks at the event
link as well.

```mermaid
stateDiagram-v2
    [*] --> Ready: create
    Ready --> Running: selected
    Running --> Ready: pre-empted or yields
    Running --> Blocked: delay or wait
    Blocked --> Ready: time or event
    Ready --> Suspended: suspend
    Running --> Suspended: suspend
    Blocked --> Suspended: suspend
    Suspended --> Ready: resume
    Running --> [*]: delete
```

The diagram shows that a task reaches the running state only from the ready state. A blocked task never runs directly:
it is first made ready, and then competes like any other. A task can also be deleted from the ready, blocked or
suspended state; the diagram leaves those arrows out.

## How the next task is chosen

You may wonder how much work it is to "find the highest ready priority". The course sets
`configUSE_PORT_OPTIMISED_TASK_SELECTION` to 0, so the plain method is used, and you can follow it in your head:

1. Start at `uxTopReadyPriority`, the highest priority that may have a ready task.
2. Walk down until a ready list that is not empty is found. The idle task guarantees that priority 0 is never empty.
3. Move that list's index to the next entry, and run that task.

Step 3 is the whole of round-robin scheduling. A task that becomes ready is inserted *before* the index, so it is the
last of its priority to get a turn.

The cost of step 2 grows with the number of priority levels, not with the number of tasks. That is one reason to keep
`configMAX_PRIORITIES` small. The other is memory: each level is one `List_t` of 16 bytes here. Ports for 32-bit
processors often use a bit map and a "count leading zeros" instruction instead[!]; the 8086 has no such instruction.

## When a switch happens

A switch is not only a matter of the tick. With pre-emption on, the kernel switches at once when an API call makes a
higher priority task ready: creating a task, sending to a queue, giving a mutex, resuming, sending a notification.
The tick adds two more causes: a delay expires for a higher priority task, or another ready task shares the running
task's priority (time slicing).

So with two tasks of equal priority, each gets *up to* one tick. A task that was switched in halfway between two ticks
gets only the rest of that period. Time slicing shares the processor roughly, not fairly.

## Creating and deleting

`xTaskCreate` fills the stack with the byte `0xA5` (for the high water mark), builds a first stack frame through the
port (chapter 12), and links the TCB into a ready list. If the scheduler runs and the new task is more important than
the caller, it runs before `xTaskCreate` returns.

`vTaskDelete` removes the task from its lists. What happens to the memory depends on who is deleted, for a simple
reason: nobody can safely free the floor they are standing on.

- **Another task:** the stack and TCB are freed at once.
- **The running task:** it cannot free the stack it is standing on. It is put on `xTasksWaitingTermination`, and the
  **idle task** frees it later.

A program that deletes tasks and keeps the idle task from running therefore runs out of memory. The idle task has
priority 0; one busy task at priority 1 is enough.

`vTaskDelete` does not release anything that the task *acquired*: memory from `pvPortMalloc`, open files, a held
mutex. Deleting a task from outside is safe only if you know where it is. It is better to send it a request to stop, as
Panels does, and to delete it only when it does not answer.

## The idle task

The idle task does three things in a loop with these settings: it frees deleted tasks, it yields if another task of
priority 0 is ready (`configIDLE_SHOULD_YIELD` is 1), and it goes round again. With `configUSE_IDLE_HOOK` you can add
your own function, which must never block.

The port does not stop the processor in the idle loop. A DOS program built this way keeps the processor busy all the
time, which an emulator or a laptop notices[!].

## Priorities in Panels

The shell runs at priority 2 and every program at priority 1; `configMAX_PRIORITIES` is 4. The Task Manager calls
`uxTaskGetSystemState`, which suspends the scheduler and copies a record for each task. The record is a snapshot: by
the time it is drawn, it may be out of date. The task that asks is always reported as running, because it is the one
that runs at that moment.

## Pitfalls

If a task behaves strangely, check these first:

- Passing the address of a local variable of `main` as the task parameter. This port leaves `main`'s stack intact,
  but other ports reuse that memory[!]. Use a `static` object or a constant.
- Letting a task function return. This port puts no safety net behind the function: the return takes two of the filler
  words of the initial stack as an address and jumps into nowhere.
- Calling `vTaskSuspend` as a synchronization tool. A resume that arrives *before* the suspend is lost. Notifications
  and semaphores remember it.
- Assuming that the order of creation decides the order among equal priorities. It does for the first round, but the
  program should not depend on it.

## Your next step

Change the priorities in chapter 2's program, write down what you expect before you run it, and compare. When your
predictions come true, continue with [the tick, delays and periodic work](03-time.md).

## Further reading

- The comments in `include/task.h` of the kernel describe each function and its options.
- Richard Barry, *Mastering the FreeRTOS Real Time Kernel*, the chapter on task management.

[Previous in depth](01-why-a-kernel.md) | [Back to chapter 2](../02-tasks.md) | [Next in depth](03-time.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
