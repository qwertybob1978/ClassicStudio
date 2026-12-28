# 8. The keyboard: a paddle game: in depth

[Back to the chapter](../08-keyboard.md)

Welcome. A game feels good when the keyboard answers at once. Here you see how a key travels to your program, why a held
key stutters, and what makes a game fair.

## From key to string

A PC keyboard sends a *scan code* when a key goes down and another when it comes up. The codes name positions, not
letters. An interrupt routine in the BIOS turns them into characters, applies Shift and Caps Lock, and puts the result
in a small ring of memory, the *type-ahead buffer*. It has room for 15 keys; when it is full the machine beeps and
drops the rest.

```mermaid
sequenceDiagram
    participant K as keyboard
    participant B as BIOS
    participant Q as buffer
    participant P as program
    K->>B: scan code
    B->>Q: character
    P->>Q: INKEY$
    Q-->>P: oldest key, or nothing
```

The diagram shows that the program never talks to the keyboard: it takes the oldest key from a queue that the BIOS
fills.

`INKEY$` is therefore a question about the past, "was a key typed?", and not about the present, "is a key held?".

## Special keys

Arrow and function keys have no ASCII character, so they need special treatment. The BIOS reports them as two values, a zero (or `E0h`) followed by the
scan code. The runtime reads both and translates the four arrows:

| Key | `ASC(k$)` |
|---|---|
| Up, Down | 128, 129 |
| Left, Right | 130, 131 |
| Enter | 13 |
| Backspace | 8 |
| Tab | 9 |
| Esc | 27 |

Other special keys (function keys, Home, Page Up) give an empty string: they are consumed and lost. These codes are the
runtime's own, the same on every machine, which is why the program need not know about scan codes.

## Held keys

Games often want to know whether a key is being held down, and that is harder than it sounds. A held key produces one character, then nothing for a moment, then a stream: the *typematic* delay and repeat rate,
typically about half a second and about ten a second on PCs of the period, and set by the keyboard or BIOS rather than
by your program. This gives the familiar stutter when a paddle starts to move. Exercise 2 asks you to improve it. One
approach is momentum: remember the last direction and keep moving until another key arrives.

A true "is it down" test needs the program to handle the keyboard interrupt itself. That is possible in C and assembly
language, not in RetroBASIC.

## Do not let keys pile up

This loop reads one key per round. If keys arrive faster than rounds, the paddle carries on moving after you have let
go. Drain the buffer and act on the last key, which keeps the game responsive:

```basic
k$ = INKEY$
DO
  n$ = INKEY$
  IF n$ = "" THEN EXIT DO
  k$ = n$
LOOP
```

Before a question such as "Play again?" drain the buffer too, so that a key pressed during the game does not answer it.

## The game loop

Input, update, draw, wait: nearly every action game since the earliest ones has this shape. The order matters. Reading
input first and drawing straight after the update keeps the delay between key and picture short.

The wait here is a counting loop, whose length depends on the processor (see
[chapter 7](07-graphics.md)). Two further effects make the speed uneven: the BIOS calls that draw take time, and a
round in which something is drawn takes longer than one in which nothing is. Professional loops wait for a clock tick
instead, so that each round lasts equally long; a PC's standard tick comes about 18.2 times a second.

## Making the game fair

The ball starts in a random column and takes nine steps to fall. If the paddle moves one column per step, a ball that
starts more than nine columns beyond either end of the paddle cannot be reached, however quick the player. The board is
20 wide. Either limit the distance when choosing the new column, or let the paddle move two columns per key. Checking
that a game *can* be won is part of designing it.

## Further reading

- [PC timer and input](../../../retro-reference/pc-timer-input.md) in this repository.
- Robert Nystrom, *Game Programming Patterns*, the chapter on the game loop.

## Your next step

Add the small loop that drains the key buffer to your paddle game and feel the difference. Then ask a friend to play, and
watch what they find hard. [Chapter 9](../09-time-and-sound.md) adds time and sound.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
