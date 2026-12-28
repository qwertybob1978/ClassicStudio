# 9. Memory under DOS: in depth

[Back to the chapter](../09-dos-memory.md) | Reference material for advanced readers.

## The first megabyte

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

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
