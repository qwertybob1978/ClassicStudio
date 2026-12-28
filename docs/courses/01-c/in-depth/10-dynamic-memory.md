# 10. Allocating and releasing memory: in depth

[Back to the chapter](../10-dynamic-memory.md)

Welcome! `malloc` and `free` look like magic, but behind them is a simple list that you could write yourself. Once you
see it, fragmentation and leaks stop being mysteries.

## How a heap works

A typical allocator keeps a small **header** before each block, holding at least its size, and links the free blocks in a
list. `malloc` searches the list; `free` returns the block and, in a good implementation, joins it with free neighbours.

```mermaid
flowchart LR
    A[used] --> B[free 40]
    B --> C[used]
    C --> D[free 200]
```

**Fragmentation** follows: enough memory may be free in total while no single piece is large enough. Long-running
programs with many sizes suffer most.

## Portability notes

- `malloc(0)` may return a null pointer or a unique small block. We measured both: null with 16-bit Watcom, not null
  with MinGW GCC. Do not treat null as failure when you asked for nothing.
- `free(NULL)` is allowed and does nothing.
- `realloc` returns null on failure and leaves the old block intact, so never assign its result straight back.
- The size of a request is a `size_t`, which is 16 bits in real mode. `count * sizeof *p` can wrap round to a small
  number; check `count` first.

## Near and far heaps

In Open Watcom the near heap lives inside the data segment (`_nmalloc`), the far heap elsewhere (`_fmalloc`, `_ffree`).
Blocks larger than 64 KB need the *huge* functions (`halloc`). Plain `malloc` follows the memory model.

## Finding faults without special tools

Wrap the allocator in your own functions and keep a count, or store guard bytes before and after each block and check
them on release:

```c
static long live_blocks = 0;

void *take(size_t size)
{
    void *p = malloc(size);
    if (p != NULL) ++live_blocks;
    return p;
}
```

A count that is not zero at exit means a leak. Watcom also supplies `_heapchk`, which reports a damaged heap.

## Alternatives to the heap

You do not have to use the heap at all. Each of these gives up some freedom and gets certainty in return.

| Technique | Idea | Cost |
|---|---|---|
| fixed array | a capacity chosen at compile time | unused room |
| pool | equal blocks on a free list | one size only |
| arena | allocate by moving a pointer, release all at once | no single release |

Games favour these because they cannot fail in the middle of play and take constant time. The classic Macintosh took
another road to fight fragmentation: **handles**, pointers to pointers, let the system move a block while programs kept
the handle.

## Your next step

Wrap `malloc` and `free` as shown and print the count when your program ends. If it is not zero, you have a friendly
little puzzle to solve.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
