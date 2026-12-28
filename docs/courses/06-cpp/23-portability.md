# 23. The same program on the Amiga: portability

## Goal

At the end you can say what in your program depends on the machine, and keep that part small.

## Explanation

The PanelsPP programs also run on Amiga Panels (`PANELSPP=1`, see the
[Panels manual](../../userManual.md#amiga-panels)). The window classes do not change. What differs:

| | MS-DOS, 8088 | Amiga, 68000 |
|---|---|---|
| `int` | 2 bytes | 4 bytes |
| byte order | low byte first | high byte first |
| screen | Hercules, CGA, VGA | colour or mono |
| file names | 8 + 3 | long |

**Design lesson: depend on what you state.** Need more than 32767? Write `long`. Save a number? Write its bytes one by
one, in an order you choose.

**Coding standard rule.** No structure is written to a file as it lies in memory.

**Practice: continuous integration.** Build for every machine often, not at the end.

**Testing: the same result everywhere.** The model tests run on the PC; each target is then built and looked at.

## Follow along

Run `python build.py 23`. Then build one example for DOS with `platforms/panelspp/build-dos.ps1`.

## Exercises

1. Find every `int` in your model that can pass 32767.
2. Write and read your application's file with the byte functions.

## Solutions

[`solutions/ch23.cpp`](solutions/ch23.cpp).

## What can go wrong

- "Works on my PC": `int` is 4 bytes there. Build with `wpp -wx -we` early.
