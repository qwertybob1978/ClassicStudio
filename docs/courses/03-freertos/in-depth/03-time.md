# 3. The tick, delays and periodic work: in depth

[Back to chapter 3](../03-time.md) | [Course index](../README.md)

Welcome. Time is where many multitasking programs go subtly wrong, so you are wise to look more closely. Here you can
see where the tick comes from, what the kernel does at each one, why a delay is never quite the length you asked for,
and how to compare times safely.

The kernel and port behaviour was read from the FreeRTOS source V11.3.1; the figures were measured or computed for this
course. The mark [!] shows what comes from general knowledge and was not checked against a source here.

## The hardware behind the tick

The PC's interval timer (an Intel 8253 or 8254, or a copy of it[!]) counts down from a 16-bit divisor at about
1.193182 MHz[!]. Channel 0 is connected to interrupt 8. The BIOS programs it with a divisor of 65536 (written as 0),
which gives about 18.2065 interrupts per second[!].

The DOS port reprograms channel 0 as `1193180 / configTICK_RATE_HZ`. It remembers the original handler on
interrupt 81h and calls it on every *n*th tick, so that the DOS clock and the floppy motor time-out keep working[!].
The table shows why the choice of rate matters to the hardware, not only to your program:

| `configTICK_RATE_HZ` | divisor wanted | divisor written | real rate | DOS tick called every |
|---|---|---|---|---|
| 18 | 66287 | 751 | 1589 Hz | 1 tick |
| 19 | 62798 | 62798 | 19.0 Hz | 1 tick |
| 36 (course) | 33143 | 33143 | 36.0 Hz | 2 ticks |
| 72 (Panels) | 16571 | 16571 | 72.0 Hz | 4 ticks |
| 1000 | 1193 | 1193 | 1000 Hz | 55 ticks |

The first row is a real trap. The divisor does not fit in 16 bits, and the port writes only the two low bytes. With
the unmodified port, a delay of 18000 ticks in a build configured for 18 Hz took about twelve seconds in DOSBox 0.74.
The course used that setting at first. The page for [chapter 1](01-why-a-kernel.md) gives the details.

The rows for 36 and 72 Hz have a smaller error. Both give 18 calls per second to the DOS handler, a little under
18.2065, so the DOS clock loses about 1.1 per cent while the program runs: roughly a quarter of an hour a day
(arithmetic, not measured).

## What one tick does

It is worth knowing what you pay for many times each second. `xTaskIncrementTick` is called from the timer interrupt.
It:

1. does nothing but count a *pended tick* if the scheduler is suspended;
2. adds one to the tick count;
3. if the count wrapped to 0, swaps the two delayed lists;
4. if the count has reached `xNextTaskUnblockTime`, moves every task whose time has come to its ready list;
5. asks for a switch if a woken task is more important than the running one, or if the running task shares its
   priority with another ready task.

The delayed list is **sorted by wake time**. The interrupt only has to look at its head, and `xNextTaskUnblockTime`
lets it usually look at nothing at all. The work of keeping the list sorted is paid by the task that goes to sleep.

```mermaid
flowchart TD
    A[Task calls a delay] --> B[Wake time = now + ticks]
    B --> C{Did the sum wrap?}
    C -- no --> D[Insert in the current delayed list]
    C -- yes --> E[Insert in the overflow list]
    F[Tick count wraps to 0] --> G[Swap the two lists]
```

The diagram shows how 16-bit wake times stay in the right order: times beyond the wrap wait in a second list, and the
lists change places when the counter itself wraps.

## Delays are counted in tick boundaries

Why does a delay seem a little short now and then? Because a delay of *n* ticks ends at the *n*th tick interrupt from
now, not *n* whole periods later. The first of those may be due in a microsecond. The real duration is therefore
between *n* - 1 and *n* tick periods, plus the time until the task actually gets the processor. To wait **at least** a
given time, add one tick.

`vTaskDelay(0)` does not wait; it only offers the processor to another task of the same priority.

## Converting milliseconds

Writing times in milliseconds keeps your code readable, but you should know what the conversion does.
`pdMS_TO_TICKS(ms)` multiplies by the tick rate, divides by 1000 and **rounds down**. These values were printed by a
program built with the course settings (36 ticks per second):

| Milliseconds | Ticks |
|---|---|
| 1 | 0 |
| 20 | 0 |
| 27 | 0 |
| 28 | 1 |
| 50 | 1 |
| 100 | 3 |
| 500 | 18 |
| 1000 | 36 |
| 5000 | 180 |

Watch the small values: a delay of 0 ticks is no delay at all. A loop with `vTaskDelay(pdMS_TO_TICKS(20))` never
blocks, and so it starves every lower priority. Panels rounds up instead: `(milliseconds * rate + 999) / 1000`.

The result is also cut to the width of `TickType_t`. With 16 bits, more than 65535 ticks wraps around: at 72 Hz that
is any wait longer than about 910 seconds.

## `vTaskDelayUntil` in detail

`vTaskDelayUntil` is a macro over `xTaskDelayUntil`. The function adds the period to your stored wake time, works out
whether that moment is still in the future (allowing for the wrap), and sleeps only if it is. It always updates the
stored time by exactly one period and returns `pdFALSE` if it did not sleep.

So after an overrun the task does **not** wait, and it keeps not waiting until the schedule has caught up. Three missed
periods give you three runs in quick succession. That is right for a counter and wrong for, say, an animation. Version
11.3.1 also offers `xTaskPeriodicDelay`, which skips the missed periods, sleeps until the next one, and returns how
many periods have passed.

The arithmetic cannot tell "a little late" from "nearly a whole counter period early". If a task can fall behind by
more than the range of the counter, the schedule is meaningless.

## Comparing times across the wrap

`(TickType_t)(now - start) >= period` is correct because unsigned subtraction works modulo 65536. It stays correct as
long as the true elapsed time is less than 65536 ticks. `now >= start + period` is wrong: the sum can wrap to a small
number.

The cast matters. In C, operands narrower than `int` are promoted[!]. Here `int` is 16 bits and the problem does not
show, but the same source on a 32-bit compiler with a 16-bit tick type can give a negative `int`. Keep the cast: it
costs nothing and your code stays correct when it moves.

| Tick rate | A 16-bit counter wraps after |
|---|---|
| 19 Hz | about 57 minutes |
| 36 Hz | about 30 minutes |
| 72 Hz | about 15 minutes |
| 1000 Hz | about 65 seconds |

For time-limited waits on queues the kernel does more than subtract. It records the number of wraps as well
(`TimeOut_t`), so that a task which was held up for a long time does not mistake an expired wait for a fresh one.

`portMAX_DELAY` is `0xFFFF` here. In a queue or semaphore wait it means "no limit" when `INCLUDE_vTaskSuspend` is 1.
In `vTaskDelay(portMAX_DELAY)` it is simply a delay of 65535 ticks.

## Choosing a tick rate

A faster tick gives finer delays and shorter time slices, and costs an interrupt each time. The handler of this port
saves twelve words of registers, calls `xTaskIncrementTick` and often switches. On a 4.77 MHz 8088 that is a noticeable
part of a millisecond[!]; measure it on the machine you care about. Most designs need the tick only as a time-out. Work
that needs precise timing belongs to a hardware timer and its interrupt.

## Keeping the time of day

The tick count is the kernel's own ruler. It does not know the date, and it falls behind if interrupts are held off for
longer than one period, because the interrupt controller remembers only one pending timer interrupt[!]. The Panels Clock
asks the BIOS for its count instead. For real calendar time, ask the real-time clock or DOS.

## Pitfalls

Each of these gives a program that works in a short test and drifts or stops later:

- `vTaskDelayUntil` with a wake variable that was never set: initialize it with `xTaskGetTickCount()`.
- Adding `vTaskDelay` calls after a `vTaskDelayUntil` in the same loop and still expecting a fixed period.
- Timing anything while the scheduler is suspended: the tick count does not move then.

## Your next step

Run chapter 3's program with a longer `busy` call and predict both columns of times before you look. Then go on to
[queues](04-queues.md), where the block time you have just studied becomes a design tool.

## Further reading

- `tasks.c`: `xTaskIncrementTick`, `xTaskDelayUntil`, `xTaskCheckForTimeOut`.
- In this repository: [pc-timer-input.md](../../../retro-reference/pc-timer-input.md).

[Previous in depth](02-tasks.md) | [Back to chapter 3](../03-time.md) | [Next in depth](04-queues.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
