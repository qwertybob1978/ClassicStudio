# 12. Input, timing and the game loop: in depth

[Back to the chapter](../12-game-loop.md)

Welcome! A game that runs at the right speed on every machine is a small piece of craftsmanship. This page shows you the
clock of the PC, the screen retrace, the keyboard and the random numbers behind it.

## Three ways to pace a loop

Why compare them? Because the first idea most of us try is the first row, and it breaks as soon as the machine changes.

| Method | Behaviour | Drawback |
|---|---|---|
| run freely | speed follows the processor | unplayable on another machine |
| wait for the retrace | one step per screen refresh | tied to the refresh rate |
| fixed time step | a timer says how many updates are due | a little more code |

With a **fixed time step** the program accumulates elapsed time and runs as many updates of equal length as fit, then
draws once. The game then behaves the same on fast and slow machines.

```mermaid
flowchart TD
    A[measure elapsed time] --> B{a whole step due}
    B -->|yes| C[update once]
    C --> B
    B -->|no| D[draw]
    D --> A
```

## The PC's clock

The programmable interval timer is fed with about 1.193182 MHz. Its channel 0 divides this by 65,536 by default and
raises interrupt 8 about **18.2 times a second**. The BIOS counts these ticks in a double word at `0040:006C`, which
returns to zero at midnight. For finer timing a program reprograms the divisor and must pass every eighteenth-of-a-second
step on to the BIOS. Details are in [PC timer and input](../../../retro-reference/pc-timer-input.md).

## The retrace

On colour adapters bit 3 of port `3DAh` is set during the vertical retrace. A Hercules card has its own status port,
`3BAh`, with different bit meanings (see [PC video](../../../retro-reference/pc-video.md)). Waiting for the retrace means
waiting for the bit to clear and then to set, so that a whole retrace period lies ahead. Always bound such a wait with a
counter, because the hardware may not behave as expected.

## The keyboard

The BIOS service `int 16h` delivers key presses with the repeat delay of typing. Games that need to know which keys are
**held down** install a handler for interrupt 9 and read **scan codes** from port `60h`: one code when a key goes down
and another, with the top bit set, when it is released. The old handler must be restored before the program ends, or the
machine is left without a keyboard.

## Random numbers

`rand` is commonly a linear congruential generator: `next = state * a + c`. The low bits of such generators tend to be
poor, and `rand() % n` is slightly biased unless `n` divides the range evenly (`RAND_MAX` was 32767 in our builds). Seed
once, with `srand`, from something that varies, such as the time of the first key press; keep a fixed seed while testing
so that a fault can be repeated.

## Your next step

Run your game in DOSBox with a low and a high `cycles` value. If it plays the same both times, your loop is in good
shape.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
