# 9. Memory under DOS: in depth

[Back to the chapter](../09-dos-memory.md)

Welcome! The memory of an early PC has a map with a long history, and knowing your way round it explains many things
that otherwise look like magic. Come and explore.

## The first megabyte

You need this map whenever your program writes to the screen or reads something the BIOS keeps for you.

```mermaid
flowchart TD
    A["00000: interrupt vector table"] --> B["00400: BIOS data area"]
    B --> C["DOS, drivers and programs"]
    C --> D["A0000: video memory"]
    D --> E["C0000: adapter ROMs"]
    E --> F["F0000: system BIOS"]
```

| Region | Contents |
|---|---|
| `0000:0000` | 256 interrupt vectors of 4 bytes each |
| `0040:0000` | BIOS data area, for example the tick count at offset `6Ch` |
| up to 640 KB | *conventional memory* for DOS and programs |
| `A000h` | EGA and VGA graphics |
| `B000h` | monochrome text and Hercules |
| `B800h` | colour text and CGA |
| above | adapter ROMs, upper memory, system BIOS |

More detail is in the repository's [PC memory](../../../retro-reference/pc-memory.md) and
[PC video](../../../retro-reference/pc-video.md) notes.

## How DOS hands out memory

DOS keeps a small **memory control block** before each allocation. Programs reach the allocator through interrupt `21h`:
function `48h` allocates, `49h` frees and `4Ah` resizes, all in units of 16 bytes (*paragraphs*). A program normally
receives all free memory when it starts; the C start-up code gives back what it does not need.

## Beyond one megabyte

Programs soon needed more than 640 KB, and several answers appeared. You will see these names in manuals and settings
of old software:

| Scheme | Idea |
|---|---|
| EMS | pages of 16 KB are mapped into a 64 KB window below 1 MB |
| XMS | blocks above 1 MB are copied to and from on request |
| UMB | gaps between the adapters are filled with RAM |
| HMA | just under 64 KB above 1 MB, reachable from real mode |
| DOS extender | the program runs in 32-bit protected mode (DOS/4GW is a well-known one) |

The HMA exists because of an accident of arithmetic. `FFFF:0010` is the first byte above 1 MB; an 8086 has only twenty
address lines and wrapped such addresses to zero, while the 80286 did not. To keep old programs working, PC designers
added a switch for the twenty-first line, the **A20 gate**, traditionally controlled through the keyboard controller.

## Memory models in one table

Why choose at all? Small pointers are faster and shorter; large ones reach more memory. The model is that choice, made
for the whole program.

| Model | Code | Data |
|---|---|---|
| small | one segment | one segment |
| medium | several | one |
| compact | one | several |
| large | several | several |
| huge | several | several, with objects over 64 KB |

In our measurement a data pointer and a function pointer were 2 bytes in the small model and 4 in the large model.

## Protection

Real mode has none. A wrong far pointer can overwrite an interrupt vector, and the machine then fails at the next timer
tick, far from the guilty line. This is why it pays to test logic on a protected PC first and to keep hardware access in
one small module.

## Your next step

Build a program that prints the address of a global variable, a local variable and a function in the small and in the
large model. Then find those addresses on the map above.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
