# 29. Memory faults: in depth

[Back to the chapter](../29-memory-faults.md)

Welcome! Memory faults are the classic puzzles of C and C++. When you know their names and have a few tools, they become
much less mysterious.

## A taxonomy

Why name them? Because each kind has its own typical signs and its own best tool.

| Fault | Description |
|---|---|
| leak | memory no longer reachable and not freed |
| dangling pointer | use after release, or of a dead local |
| double free | the same block released twice |
| overflow | writing past the end of a block or array |
| uninitialized read | using a value never written |
| mismatch | `new[]` with `delete`, `malloc` with `delete` |

## Real mode

There is no protection: a stray write through a null pointer lands in the interrupt vector table at address zero. Watcom's
run-time can check for a damaged start of the data segment ("NULL assignment detected") when the program ends, in memory
models where that applies.

## Instrumentation

**AddressSanitizer** surrounds blocks with poisoned zones and checks each access; it is available with GCC and Clang on
Linux (and so in WSL), and is usually absent from MinGW. **UndefinedBehaviorSanitizer** catches overflow and bad shifts.
**Valgrind** runs the program on a simulated processor, needs no rebuild and is slower.

## Home-made checks

```mermaid
flowchart LR
    A[guard bytes] --> B[your block] --> C[guard bytes]
```

Fill the guards with a known pattern on allocation and check them on release. To measure stack use, fill the stack area
with a pattern and later find the deepest byte that changed; FreeRTOS offers this as a "high water mark" for each task.

## Design against faults

One owner per block; scoped objects rather than manual release; fixed capacities with checked indexes; and no pointer
arithmetic where an index will do.

## Your next step

Plant one of these faults in a test program on purpose and run it under AddressSanitizer. Reading your first report on a
known fault makes the next one easy.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
