# 9. Time and sound: in depth

[Back to the chapter](../09-time-and-sound.md)

Welcome. Why is `SLEEP 1` sometimes much shorter than a second? How does a PC make a beep? You will find the answers
here, together with a table of musical notes for later projects.

## Clocks in a PC

A PC has a programmable interval timer (an 8253 or 8254) driven at 1,193,182 Hz. Its first channel is set to divide by
65,536, which gives the BIOS *tick* about 18.2 times a second, or every 55 milliseconds. DOS keeps the date and time
from it, and ATs and later machines also have a battery-backed clock.

RetroBASIC exposes none of that detail. `TIMER` is the number of *whole seconds* since the program started, obtained on
DOS from the C function `time`. It is not the number of seconds since midnight, as in GW-BASIC. It is held in 15 bits,
so it returns to 0 after 32,768 seconds, a little over nine hours.

## What SLEEP 1 really waits

`SLEEP n` waits until the second counter has advanced by `n`. The counter advances at moments of its own, not when you
call. If you call just before it changes, the first "second" is over almost at once.

```mermaid
sequenceDiagram
    participant P as program
    participant C as clock
    Note over C: second 4 is nearly over
    P->>C: SLEEP 1
    C-->>P: second 5 begins
    Note over P: waited far less than 1 s
```

The diagram shows a call made late within a second, which returns as soon as the next second starts.

So `SLEEP n` lasts between *n* - 1 and *n* seconds. In a countdown only the first step is short, because each later
`SLEEP` begins just after a change. When measuring with `TIMER`, a difference of 3 means anything from just over 2 to
just under 4 seconds. To time the user's typing more finely you need the BIOS tick, which means C.

A key pressed during `SLEEP` ends the wait **and is consumed**: a following `INKEY$` does not see it. A key already
waiting in the buffer ends it at once, so drain the buffer before a timed pause.

## Machines without a clock

The Apple II, CP/M machines and the BBC Micro have no clock that the runtime can use, so `TIMER` and `SLEEP n` are
rejected when you build the program, rather than leaving it waiting for ever. With `#IF HAS("timer")` a program can do
something else on those machines.

## The speaker

The PC speaker is a single cone that the computer can push out or let back. Timer channel 2 can drive it with a square
wave; the program loads a divisor and opens a gate at port `61h`. The pitch is 1,193,182 divided by the divisor.

`BEEP` sounds 880 Hz for 150 milliseconds, through the C functions `sound`, `delay` and `nosound`. The program does
nothing else meanwhile.

## Notes and frequencies

If you want to play a tune, you need to know which number stands for which note. Western tuning divides the octave, a doubling of frequency, into twelve equal semitones, so each is the twelfth root of
2 (about 1.05946) above the one before. With A above middle C at 440 Hz:

| Note | Hz | Divisor |
|---|---|---|
| C | 261.63 | 4561 |
| C# | 277.18 | 4305 |
| D | 293.66 | 4063 |
| D# | 311.13 | 3835 |
| E | 329.63 | 3620 |
| F | 349.23 | 3417 |
| F# | 369.99 | 3225 |
| G | 392.00 | 3044 |
| G# | 415.30 | 2873 |
| A | 440.00 | 2712 |
| A# | 466.16 | 2560 |
| B | 493.88 | 2416 |

Halve the divisor for the octave above. RetroBASIC has no `SOUND` or `PLAY` statement yet, so this table is for
those who write that part in C.

## Arithmetic with time

Users think in minutes and seconds, while `TIMER` counts only seconds. Minutes and seconds come from division and remainder, and a leading zero from string handling:

<!-- basic: d09a -->
```basic
t = 605
PRINT LTRIM$(STR$(t \ 60)); ":"; RIGHT$("0" + LTRIM$(STR$(t MOD 60)), 2)
```

<!-- output: d09a -->
```text
10:05
```

## Further reading

- [PC sound](../../../retro-reference/pc-sound.md) and [timer and input](../../../retro-reference/pc-timer-input.md) in
  this repository.
- Hermann von Helmholtz, *On the Sensations of Tone*, for why some intervals sound well together.

## Your next step

Print `TIMER` before and after a `SLEEP 3` a few times and compare what you see with the explanation above. Measuring is
how programmers find the truth. Then meet windows and buttons in [chapter 10](../10-windows.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
