# 12. Porting: what a kernel port does: in depth

[Back to chapter 12](../12-porting.md) | [Course index](../README.md)

Welcome. The port is where the kernel meets the machine, and it is small enough for you to understand completely. Here
you can follow an interrupt from its first push to the other task's last pop, and see which assumptions the DOS port
makes without saying so.

This page was written from `port.c`, `portmacro.h` and `portcomn.c` of the FreeRTOS V11.3.1 port `oWatcom/16BitDOS`,
the repository's `portasm.h`, and a disassembly of the object file built by the course's `build.bat`. The mark [!]
shows what comes from general knowledge and was not checked against a source here.

## The interface of a port

To move a kernel to a new machine, you supply only a short list of things. That short list is why FreeRTOS runs on so
many processors.

| The port supplies | Here |
|---|---|
| types: `StackType_t`, `BaseType_t`, `TickType_t` | 16, 16 and 16 bits |
| `portSTACK_GROWTH`, `portBYTE_ALIGNMENT` | -1 (downwards), 2 |
| `portENTER_CRITICAL`, `portEXIT_CRITICAL` | `pushf`/`cli`, `popf` |
| `portYIELD` | `int 80h` |
| `pxPortInitialiseStack` | builds the first frame of a task |
| `xPortStartScheduler`, `vPortEndScheduler` | vectors, timer, first task; and the way back |
| the tick handler | calls `xTaskIncrementTick` and switches |

`portable.h` includes the port's header according to the compiler's include path, and everything else in the kernel is
plain C. The port is a few hundred lines.

## The frame of an interrupt function

You will not find the register saving in the C source, because Open Watcom's `__interrupt` keyword generates the
prologue and epilogue for you. In this build the prologue is:

```text
push ax     push cx     push dx     push bx
push sp     push bp     push si     push di
push ds     push es     push ax     push ax
mov  bp,sp  cld
```

The epilogue pops in reverse, pops the saved stack pointer into `bx` without using it, and ends with `iret`. The eight
registers appear in the order of the 80186 instruction `pusha`, but as separate pushes, which an 8086 can execute. The
two extra words at the bottom stand in the places of `gs` and `fs` in the compiler's register structure (`INTPACKW` in
Open Watcom's `i86.h`); the port's own comment says it does not know why they are there.

## A context switch is one change of stack

```mermaid
sequenceDiagram
    participant A as Task A
    participant I as Interrupt handler
    participant B as Task B
    A->>I: tick or int 80h
    I->>I: registers pushed on stack A
    I->>I: save ss and sp in TCB of A
    I->>I: vTaskSwitchContext picks B
    I->>I: load ss and sp from TCB of B
    I->>B: registers popped from stack B, iret
```

The diagram shows that the same handler is entered for one task and left for another. Only the stack pointer changes
in the middle; the instructions that follow are still the handler's own. That is why all frames must have exactly the
same shape, whether they were made by the tick or by a yield.

The two handlers differ at the end: after a tick the handler acknowledges the interrupt controller (or calls the old
DOS handler, which does), and after a yield it does not, because `int 80h` did not come from the controller.

## The first frame of a new task

A new task has never been interrupted, so how can it be "resumed"? `pxPortInitialiseStack` forges what the handler
would have left behind. From the high address downwards:

| Words | Content | Taken by |
|---|---|---|
| 5 | `1111h` to `5555h`, fillers | nothing |
| 3 | flags `0202h` (interrupts on), code segment, offset of the function | `iret` |
| 8 | `ax` = offset of the parameter, `cx`, `dx` = segment of the parameter, `bx`, `sp`, `bp`, `si`, `di` | the pops |
| 2 | `ds` of the program, `es` | the pops |
| 2 | two dummy words | the pops |

The parameter arrives in `dx:ax` because that is where Open Watcom's calling convention expects a far pointer
argument. Twenty words are used before the task executes one instruction.

## Starting and ending

`xPortStartScheduler` saves three vectors (8, 80h, 81h), programs the timer, points interrupt 80h at the yield
handler, moves the old timer handler to 81h, installs the new one on 8, and calls `setjmp`. Then `portFIRST_CONTEXT`
loads the first task's stack and executes `iret`.

`vPortEndScheduler` calls `longjmp`, which brings back the stack of `main`. The exit code restores the timer handler,
the default divisor and the two borrowed vectors, and enables interrupts.

## The 8086 and `popa`

The upstream `portFIRST_CONTEXT` uses `popa`, an instruction of the 80186 and later[!], which an 8088 does not have. The
repository's `portasm.h` replaces it with seven pops and an `add sp,2` that skips the stored stack pointer, so that the
first task also starts on an 8088 or 8086. (The NEC V20 does have `popa`[!].) The course's build picks this header up
because its include directory comes before the port's own.

## The tick arithmetic

The timer setup is short enough for you to read in full:

```c
ulOutput = ulPIT_CONST / ulTickRateHz;          /* ulPIT_CONST is 1193180 */
portOUTPUT_BYTE( usPIT0, ( uint16_t )( ulOutput & ( uint32_t ) 0xff ) );
ulOutput >>= 8;
portOUTPUT_BYTE( usPIT0, ( uint16_t ) ( ulOutput & ( uint32_t ) 0xff ) );
```

Nothing checks that the quotient is below 65536. At 18 Hz it is 66287, and the timer receives 751. The second half of
the job, chaining to DOS, uses `portTICKS_PER_DOS_TICK`, the tick rate divided by 18.20648 and rounded: 1 for 18 Hz, so
the DOS handler then runs on every tick, and the DOS clock races with the kernel's. This course asks for 36 Hz. A port
should reject an impossible rate at compile time:

```c
#if configTICK_RATE_HZ < 19
#error "The PC timer cannot run slower than 18.2 Hz; use 19 or more."
#endif
```

## Assumptions that the port does not state

Every port relies on things it does not check. If you change the build, look here first:

- The stack segment equals the data group, unless the program is compiled with `-zu` and data is addressed
  accordingly (chapter 8).
- Only one processor, so switching interrupts off is mutual exclusion.
- No floating point context is saved. Two tasks that use an 8087 would disturb each other.
- No macro for switching from an application's interrupt handler.
- Only 16-bit registers are saved: not the upper halves of 386 registers, nor `fs` and `gs`.

## The same jobs on a Cortex-M[!]

| Job | 16-bit DOS | ARM Cortex-M |
|---|---|---|
| Tick | timer chip on interrupt 8 | SysTick, part of the core |
| Yield | software interrupt 80h | setting the PendSV exception pending |
| Saving registers | all by the handler | half by the hardware, the rest by PendSV |
| Stacks | one `ss:sp` per task | a process stack per task, a main stack for handlers |
| Critical section | interrupt flag off | on most parts, raise the priority mask, so urgent interrupts still run |

Cortex-M performs the switch in the lowest priority exception, so that it never delays another handler. Handlers have
their own stack there, so task stacks need not allow for them. The PC has neither advantage.

A 32-bit DOS extender needs yet another port: the registers are wider, the stacks are selectors instead of segments,
and interrupts arrive through the extender. The repository's version is `platforms/dos/desktop/port32`.

## Testing a port

Be patient here, because a port fault is usually silent for a long time. Test with tasks that fill all registers with
their own pattern and check it in a loop while others yield and the tick pre-empts them; run for hours; verify that the
machine is normal after the scheduler ends (clock rate, keyboard, a second run).

## Your next step

Open `port.c` beside this page and find each step of the switch in it. It is a good feeling when there is nothing left
that looks like magic. Then finish with [the final project](13-final-project.md).

## Further reading

- The port files named at the top, about half an hour of reading.
- Intel's manuals for the 8086 family.[!]
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*.[!]

[Previous in depth](11-measuring.md) | [Back to chapter 12](../12-porting.md) | [Next in depth](13-final-project.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
