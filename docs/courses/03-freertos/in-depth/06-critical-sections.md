# 6. Critical sections and interrupts: in depth

[Back to chapter 6](../06-critical-sections.md) | [Course index](../README.md)

Welcome. Lost updates are among the hardest faults to find, because they hide until the timing is just wrong. Here you
can see how this port switches interrupts off, what that costs, which operations are safe on an 8086, and why the
RetroLink ring buffer needs no lock.

The port and kernel behaviour was read from FreeRTOS V11.3.1. The mark [!] shows general knowledge of the hardware that
was not checked against a source here.

## How this port implements a critical section

```c
#pragma aux portLOCAL_ENTER_CRITICAL =  "pushf" "cli";
#pragma aux portEXIT_CRITICAL        =  "popf";
```

(Shortened from `portmacro.h`.) Entering saves the flags on the stack and clears the interrupt flag. Leaving restores
the flags. It is worth knowing this trick, because it has two consequences for your own code:

- **Nesting works** without a counter. The inner exit restores "interrupts off", the outer one restores the original
  state. It is also safe inside an interrupt handler.
- **Enter and exit must pair in the same function**, on every path. The saved flags lie on the stack; a `return` between
  the two leaves them there, and the function then returns to a wrong address.

`taskDISABLE_INTERRUPTS` and `taskENABLE_INTERRUPTS` are plain `cli` and `sti`. They do not nest.

## What switching interrupts off does, and does not do

`cli` holds off the maskable interrupts: timer, keyboard, serial ports, disk. It does not stop the non-maskable
interrupt or direct memory access[!]. Because the task switch is driven by interrupts, no other task can run either,
unless you call a function that yields: the software interrupt `int 80h` is not affected by the flag. That is why you
must not call a blocking function inside the section.

Keeping your sections short matters, because while interrupts are off:

- at most one request per line is remembered by the interrupt controller[!]; a second timer tick is lost;
- a serial chip without a buffer, such as the 8250[!], loses a byte if a second one has arrived completely before you
  have read the first. At 9600 bits per second with one start and one stop bit, bytes arrive about every millisecond;
- the latency of every interrupt grows by the length of the longest section in the whole program, the kernel's
  included.

## Three levels of protection

You do not always need the strongest tool. The more you switch off, the more of the program you hold up.

| Tool | Stops tasks | Stops interrupts | May block inside | Cost |
|---|---|---|---|---|
| Critical section | yes | yes | no | very low, hurts latency |
| `vTaskSuspendAll` | yes | no | no | low, delays all tasks |
| Mutex | only the tasks that want it | no | yes | higher, but selective |

Choose the narrowest one that works. A counter shared with an interrupt handler needs the first. A linked list shared
by two tasks can use the second. A file shared by three tasks wants the third.

While the scheduler is suspended, ticks are not counted directly but *pended*, and `xTaskResumeAll` replays them one
by one. `xTaskGetTickCount` therefore stands still during the suspension: a loop that waits for it to change never
ends.

## Atomicity on the 8086

Which statements can you leave unprotected? An interrupt is taken between instructions[!]. So a single instruction that
reads or writes an aligned or unaligned word cannot be torn apart by another task on a single processor. What the C
compiler produces is the real question:

| C statement | Typical code | Safe without a lock? |
|---|---|---|
| `x = 1;` with 16-bit `x` | one move | yes |
| `y = x;` | load, store | yes, the value is consistent but may be old |
| `++x;` | `inc word ptr`, or load, add, store | only if it is the single instruction |
| `long_var = 1L;` | two moves | **no** |
| reading a far pointer | `les` or `lds`, or two moves | only if it is the single instruction |

Do not rely on the third or the last row: a change of compiler or switches changes the answer. Note also that the
8088 has an 8-bit bus and moves a word in two bus cycles[!]; this does not matter for interrupts, which wait for the end
of the instruction, but it does matter for hardware that reads memory directly.

`long` is the classic trap here. A 32-bit counter read while its halves are being updated can be wrong by 65536. Read
it inside a critical section, or read the high half, the low half and the high half again, and repeat if they differ.

## What `volatile` promises

`volatile` makes the compiler perform every read and write that the source contains, in order with respect to other
volatile accesses[!]. You need it for a variable that an interrupt handler changes, or a loop may keep using a copy in a
register. It does not make an update atomic, and it orders nothing around it that is not volatile.

## The ring buffer, examined

The serial handler in RetroLink writes `ring_head`; the task writes `ring_tail`. This is safe without a lock because:

1. each index has exactly one writer;
2. each index is 16 bits and is written by one instruction;
3. the handler stores the byte **before** it publishes the new head, and both the array and `ring_head` are `volatile`;
4. the task reads the byte **before** it advances the tail.

(`ring_tail` is not `volatile`. That is tolerable here, because the task cannot run in the middle of the handler, and
the handler reads the variable afresh each time it is entered.)

One slot of the 2048 stays empty, so that "full" and "empty" can be told apart. The argument depends on a single
processor. On a multi-core machine it would also need memory barriers[!].

## Rules for interrupt handlers

A handler interrupts your program at a moment you did not choose, so it has to be a polite guest:

- Do little. Move the data, note the event, acknowledge the controller (`outp(0x20, 0x20)`; with a second controller,
  for lines 8 to 15, that one too[!]).
- Call no DOS function, and nothing that may allocate or print (chapter 9).
- Remember whose stack you are on: a handler runs on the stack of whichever task it interrupted. Every task stack must
  have room for the deepest handler.
- Among kernel functions, use only the `FromISR` forms. In this port the interrupt mask macros behind them are empty,
  because a handler already runs with interrupts off unless it executes `sti`.

A `FromISR` function cannot block and cannot switch by itself. It tells the caller that a switch is wanted, and the
port must supply the means to perform it. This DOS port supplies no macro for that.

## Race conditions that are not about `++`

Once you have learned to spot the lost update, train your eye for its relatives:

- **Check then act:** `if (queue_has_room) send` — the room may be gone.
- **Read several related values:** hour, minute, second read one by one across a change.
- **Publish before initialize:** storing a pointer where another task finds it, then filling the object.

Testing rarely finds these. Review finds them: list every datum that two contexts touch, and write beside each one what
protects it.

## Your next step

Pick one variable that two tasks in your program share and write beside it what protects it. If you cannot, you have a
candidate for a mutex or a queue. Then continue with [notifications and timers](07-notifications-and-timers.md).

## Further reading

- `portable/oWatcom/16BitDOS/PC/portmacro.h` of the kernel.
- The data sheets of the 8259A interrupt controller and the 8250 or 16550 serial chips.[!]
- In this repository: [serial-cables.md](../../../retro-reference/serial-cables.md) and
  [dos-hardware-notes.md](../../../dos-hardware-notes.md).

[Previous in depth](05-mutexes.md) | [Back to chapter 6](../06-critical-sections.md) |
[Next in depth](07-notifications-and-timers.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
