# 11. Measuring: in depth

[Back to chapter 11](../11-measuring.md) | [Course index](../README.md)

Welcome. "It feels fast enough" is where many projects stop, and you can do better. Here you can learn what to measure,
how to get a finer clock than the tick, what the kernel's statistics really tell you, and how measuring can change the
thing you measure.

The statements about the kernel and Panels were checked in the sources. The mark [!] shows what comes from general
knowledge and was not checked against a source here.

## What to measure

Name the quantity before you reach for a tool, because each answers a different question:

| Quantity | Definition | Usual tool |
|---|---|---|
| Interrupt latency | from the hardware event to the first instruction of the handler | oscilloscope or logic analyser[!] |
| Scheduling latency | from "task made ready" to "task running" | time stamps |
| Response time | from event to completed reaction | time stamps at both ends |
| Jitter | how much a period or latency varies | many samples |
| Utilization | share of time that is not idle | run time statistics |
| Head room | free stack and heap | high water marks |

Report the worst value and the conditions, and keep a small histogram if you can. An average hides what a real-time
system is judged by. A measured maximum is only the worst **that happened**; a bound needs the analysis of chapter 10.

## The resolution of the ruler

A tick difference of 0 means anything from nothing to just under one period, and a difference of 1 may be a few
microseconds. For short intervals you need a finer clock. On a PC the interval timer itself serves: read its current
count and combine it with the tick count.

```c
outp(0x43, 0x00);                       /* latch the count of channel 0 */
count = inp(0x40);
count |= inp(0x40) << 8;
```

One count is about 0.838 microseconds[!]. Two complications, both handled by `dwm_run_time_counter` in the Panels shell:

- The DOS port programs the timer in mode 3 (square wave), in which the count steps by two and runs through its
  range twice per period[!]. Panels reprograms it to mode 2, a plain countdown.
- A tick may be due but not yet counted while you read with interrupts off. The function never lets its result go
  backwards.

It divides the count by 16, giving units of about 13 microseconds, so that a 32-bit total lasts about 16 hours.

## Run time statistics

With `configGENERATE_RUN_TIME_STATS`, the kernel reads your counter at each context switch and adds the difference to
the task that was running. Properties worth knowing:

- Time spent in interrupt handlers is charged to whichever task was interrupted.
- The counter must be much finer than the tick, or short bursts that start after a tick and end before the next are
  invisible. That is exactly how periodic tasks behave.
- The total is measured from start-up, not over the last second. For a current figure, take two snapshots and
  subtract.
- The kernel adds a slice only when the counter has risen, so the one slice during which your counter wraps is not
  counted. In your own snapshots, unsigned subtraction survives one wrap; dividing totals that have wrapped does not.

## Traces

The kernel has empty macros at its decision points, named `trace...`. Define one in `FreeRTOSConfig.h` and your code
runs there, so you can watch decisions without changing the kernel. Panels uses `traceTASK_SWITCHED_IN` to map expanded
memory. A tracer records an event code and a time stamp
in a ring buffer in memory and dumps it afterwards.

```c
#define traceTASK_SWITCHED_IN()  log_event(EV_IN, pxCurrentTCB->uxTCBNumber)
```

(`uxTCBNumber` exists when `configUSE_TRACE_FACILITY` is 1.) These macros run inside the kernel, often with interrupts
off. They must be very short and must not call kernel functions that block.

## Signals you can see

The classic embedded technique is to set an output pin on entry and clear it on exit, and to watch it with an
oscilloscope[!]. On a PC, one bit of the parallel port's data register, or a byte written to the diagnostic port 80h with
a card that displays it, does the same[!]. A port write costs about a microsecond or more on old hardware[!], far less than
a `printf`. In text mode, changing a character in the corner of video memory shows at a glance that a task is alive.

## The observer effect

Every measurement costs something. Printing is the worst: it takes milliseconds, may block, and changes which task runs
next. Store numbers, print afterwards. Compare a run with and without the instrumentation, and keep the
instrumentation in the delivered build if removing it would change the timing.

## Emulators and real machines

DOSBox executes a set number of instructions per emulated millisecond, controlled by its `cycles` setting[!]. It does not
model the different duration of instructions, the 8088's small instruction queue, wait states, or the refresh of
memory[!]. Orders of execution and tick counts usually match real hardware; durations do not. State the emulator, its
version and its settings with every figure, and repeat important measurements on the target machine or a cycle-exact
emulator[!].

Check the ruler too. A build of this course once asked for 18 Hz and really ran at about 1589 Hz (see the page for
[chapter 1](01-why-a-kernel.md)), so a latency of "6 ticks" was about 4 milliseconds, not a third of a second.
Comparing the tick with a wall clock takes a minute and catches such faults.

## A measuring plan

A few minutes of planning stops you collecting numbers that answer nothing:

1. Write the requirement: "a key press is visible within 200 ms".
2. Decide the two points between which you measure.
3. Create the worst load you can: all programs open, disk busy, serial data arriving.
4. Run long enough for rare coincidences; periods that are not multiples of each other help.
5. Record maximum, sample count, build options and machine.
6. Turn the check into a script where possible, as `dwm /s` allows, so that it runs again after every change.

## Your next step

Write one requirement for a program of yours with a number in it, and measure it under the worst load you can make. If
it passes, keep the script; if it fails, you have learned something early. Then go on to [porting](12-porting.md).

## Further reading

- `dwm_shell.c` (`dwm_run_time_counter`) and `dwm_support.c` (the `stats` command) in `platforms/dos/desktop`.
- Michael Abrash, *Graphics Programming Black Book*, on timing code with the PC's timer.
- Percepio Tracealyzer and SEGGER SystemView, two tools built on the trace macros of microcontroller ports.[!]

[Previous in depth](10-design.md) | [Back to chapter 11](../11-measuring.md) | [Next in depth](12-porting.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
