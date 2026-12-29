# 8. Memory: stacks, heaps and overflow: in depth

[Back to chapter 8](../08-memory.md) | [Course index](../README.md)

Welcome. Memory faults on a PC without protection can be bewildering: the program fails somewhere far from the cause.
Here you can see where everything lives, how the heaps work, how big a stack needs to be, and what the overflow checks
can and cannot notice.

The kernel behaviour was read from the FreeRTOS source V11.3.1, and the sizes were measured with the course's build
(Open Watcom, 16-bit, large model) in DOSBox 0.74. The mark [!] shows what comes from general knowledge and was not
checked against a source here.

## The map of a course program

Real mode addresses memory as segment times 16 plus offset[!]. One segment reaches 64 KB. In the large model, code and
data may use several segments, and pointers are 4 bytes.

The course's build keeps its static data in one segment, the *data group*. The heap of `heap_4` is a static array of
24000 bytes inside it, so **every task stack is in the data group**. The kernel's code, compiled here, addresses global
variables through the stack segment register, which works only because of that. Panels moves its stacks into far
memory from `malloc` and therefore compiles with the switch `-zu`, which tells the compiler that the stack segment is
not the data segment. Mixing the two assumptions gives wild writes that no hook will catch.

It also means that the 24000 bytes of heap, your static variables and the initial stack compete for 64 KB.

## Object sizes

These figures let you estimate your program's needs before you write it:

| Object | Bytes from the heap |
|---|---|
| task with 512 words of stack | 1104 (68 TCB + 1024 stack + two headers) |
| queue, 3 items of 7 bytes | 88 |
| mutex or semaphore | 66 |
| software timer | 42 |
| notification | 0 |

## The five heaps

FreeRTOS offers five allocators because projects differ: some never free anything, others create and delete all day.

| File | Allocate | Free | Notes |
|---|---|---|---|
| `heap_1` | next free position | not possible | deterministic; for programs that create everything once |
| `heap_2` | best fit | yes, without joining neighbours | kept for old projects |
| `heap_3` | the C library's `malloc` | `free` | only adds suspension of the scheduler; size set by the linker or DOS |
| `heap_4` | first fit | yes, joins neighbours | the usual general choice |
| `heap_5` | as `heap_4` | yes | the area may consist of several separate regions |

## Inside `heap_4`

Why look inside? Because it explains both the memory you lose to bookkeeping and the way the heap can break into
pieces. Each block starts with a header: a far pointer to the next free block (4 bytes) and a size (2 bytes). Six bytes
in all. The top bit of the size says "allocated". Free blocks form one list, **sorted by address**.

- **Allocate:** walk the list from the start and take the first block that is large enough. Split it if the remainder
  would be larger than two headers (12 bytes); otherwise give the whole block.
- **Free:** find the place by address, and join with the block before and after if they touch.

Because of the top bit, with a 16-bit `size_t` a single request, header included, must be below 32768 bytes.

Both operations suspend the scheduler, and both take time that grows with the number of free pieces. They are not
suitable for interrupt handlers.

```mermaid
flowchart LR
    A[Heap: one free block] --> B[Allocate A, B and C]
    B --> C[Free B: a hole appears]
    C --> D[Free A: joins the hole]
    D --> E[Free C: one block again]
```

The diagram shows why joining matters: after all three are released, in any order, the heap is whole again.

## Fragmentation

Joining neighbours does not help when something small and long-lived sits between two holes. Then
`xPortGetFreeHeapSize` can report plenty while a large request fails. The habits that prevent it:

- create long-lived objects first, at start-up;
- allocate buffers once and reuse them, or use pools of equal blocks (a queue of pointers makes a fine pool);
- do not create and delete tasks of different stack sizes in turn.

`xPortGetMinimumEverFreeHeapSize` reports the lowest total ever. `vPortGetHeapStats` also reports the largest free
block, which is the number that answers "will the next request succeed?".

## Static allocation

With `configSUPPORT_STATIC_ALLOCATION`, functions such as `xTaskCreateStatic` take memory that you declare. Creation
cannot then fail at run time, and the linker's map shows what you use. The IDE's own DOS runtime is configured this
way, with dynamic allocation switched off. Its configuration is not the course's one.

## How big must a stack be?

This is the question that everyone asks. There is no single number, because the stack of a task must hold, at the worst
moment, all of these at once:

1. the deepest chain of your function calls, with their local variables;
2. library functions: `printf` and the file functions are large;
3. the context saved at a switch, 15 words in this port;
4. an interrupt that arrives on top, with what it calls: the tick runs `xTaskIncrementTick` and, when it chains, the
   old timer handler of the BIOS and DOS, on **your** stack;
5. DOS and BIOS services that you call, at least until they change to stacks of their own[!].

Items 4 and 5 depend on the machine and on resident programs, and a high water mark taken in DOSBox may not have seen
them. Keep a margin. A new task in this port already holds 20 words before it runs.

Static analysis of the call graph gives an upper bound for your own code; recursion and calls through pointers defeat
it. Measuring gives what happened, not what can happen. Use both.

## How the two checks work

Knowing how a check works tells you how far to trust it.

At creation the stack is filled with `0xA5`. The **high water mark** counts such bytes from the low end upwards and
divides by the size of a word. A local array that is declared but not written leaves the pattern intact and can hide
real use.

The overflow check runs inside `vTaskSwitchContext`, when a task is switched **out**:

| Value of `configCHECK_FOR_STACK_OVERFLOW` | Test |
|---|---|
| 1 | is the saved stack pointer at or below the start of the stack? |
| 2 (course and Panels) | the same, or have the lowest 16 bytes lost their pattern? |

Method 1 misses a function that dipped deep and returned before the switch. Method 2 catches most of those, but not a
write that jumps over the last 16 bytes, for instance to one end of a large array. By the time either check fires, the
neighbouring memory, often another task's TCB or a heap header, may already be damaged. That is why the Panels hook
refuses to continue.

The processor itself offers no help: the 8086 has no memory protection[!].

## Beyond 640 KB

If 640 KB is not enough, these are the usual routes[!]:

| Kind[!] | How it is reached | Available from |
|---|---|---|
| Expanded memory (EMS) | pages switched into a 64 KB window, by a driver on interrupt 67h | 8088, with a card |
| Extended memory (XMS) | copied to and from below 1 MB by a driver | 80286 |
| Upper memory | unused addresses between 640 KB and 1 MB | 80386 with a manager, or special hardware |

Expanded memory and tasks need care: the page window is a shared resource. Panels maps a task's pages back in when the
task is switched in, so a far pointer into the window is valid only for its own task. Never pass such a pointer through
a queue.

## Your next step

Open the Task Manager, use every feature of one program, and note the smallest free stack you see. Then decide on a
margin and write down why. After that, continue with [DOS and re-entrancy](09-dos-and-re-entrancy.md).

## Further reading

- `portable/MemMang/heap_4.c`, `include/stack_macros.h`.
- Paul R. Wilson and others, "Dynamic storage allocation: a survey and critical review" (1995).[!]
- In this repository: [pc-memory.md](../../../retro-reference/pc-memory.md).

[Previous in depth](07-notifications-and-timers.md) | [Back to chapter 8](../08-memory.md) |
[Next in depth](09-dos-and-re-entrancy.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
