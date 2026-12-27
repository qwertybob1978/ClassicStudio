# DOS PC hardware notes

Facts for people writing DOS drivers, in our own words. Check a value against the data sheet of the part before you
rely on it. Free source code that uses this hardware is in
[`platforms/dos/reference`](../platforms/dos/reference/README.md). More on video, sound, memory, cables, file formats
and game techniques is in the [retro programming reference](retro-reference/README.md).

## Serial port (8250 / 16450 / 16550 UART)

Usual ports: COM1 `3F8h` IRQ 4, COM2 `2F8h` IRQ 3, COM3 `3E8h` IRQ 4, COM4 `2E8h` IRQ 3. The BIOS keeps the found
addresses at `0040:0000`.

| Offset | Register |
|---|---|
| 0 | data; with DLAB set, divisor low byte |
| 1 | interrupt enable; with DLAB set, divisor high byte |
| 2 | read: interrupt identification; write: FIFO control (16550) |
| 3 | line control: word length, parity, stop bits; bit 7 is DLAB |
| 4 | modem control: DTR, RTS, OUT1, OUT2, loop back |
| 5 | line status: bit 0 data ready, bit 1 overrun, bit 5 transmit register empty |
| 6 | modem status: CTS, DSR, RI, DCD and their changes |

- The divisor is `115200 / baud`: 12 for 9600, 1 for 115200.
- On a PC the OUT2 bit must be set, or the UART's interrupts do not reach the interrupt controller.
- An 8250 or 16450 holds one received byte. At high speeds use interrupts and a ring buffer. A 16550A has a 16 byte
  FIFO; enable it and set the trigger level below 16 to leave time to respond.
- In the handler, repeat until the identification register says nothing is pending, then send end of interrupt (`20h` to
  port `20h`; for IRQ 8 to 15 also to `A0h`).
- Restore the old interrupt vector and the interrupt controller mask before the program ends.

## AdLib and Sound Blaster FM

- The FM chip (OPL2) is at `388h`: write the register number to `388h`, wait 3.3 microseconds, write the value to
  `389h`, wait 23 microseconds. The usual way to wait is to read `388h` 6 times and 35 times.
- To detect it, run one of its timers and read the status register before and after.
- OPL3 adds a second register bank at base + 2 and base + 3, and stereo.

## Sound Blaster digital sound

- `BLASTER=A220 I5 D1 H5 T6` names the base port, IRQ, 8-bit DMA, 16-bit DMA and card type.
- Reset: write 1 to base + `6h`, wait 3 microseconds, write 0, then read `AAh` from base + `Ah`.
- Commands go to base + `Ch` when bit 7 of that port is clear. `D1h` turns the speaker on for cards before the SB16.
- Play through DMA. The DMA buffer must not cross a 64 KB boundary of physical memory.
- Acknowledge the interrupt by reading base + `Eh` (8-bit) or base + `Fh` (16-bit).

## Gravis UltraSound

The card holds samples in its own memory and mixes up to 32 voices in hardware, so the processor only starts voices and
changes their pitch and volume. `ULTRASND=220,1,1,11,7` names port, two DMA channels and two IRQs. With more than 14
active voices the output rate falls below 44.1 kHz.

## Extra memory

| Interface | Find it | What it gives |
|---|---|---|
| EMS (LIM 4.0) | device name `EMMXXXX0` at interrupt `67h` | 16 KB pages mapped into a 64 KB page frame |
| XMS | `AX=4300h`, interrupt `2Fh` returns `AL=80h` | blocks above 1 MB, copied to and from conventional memory; the high memory area |
| DPMI | `AX=1687h`, interrupt `2Fh` | protected mode services for a 32-bit program |

## Game port

Port `201h`. Writing starts four one-shot timers, one for each axis. Each of bits 0 to 3 stays 1 for a time that grows
with the stick position. Bits 4 to 7 are the buttons, 0 when pressed. Time the axes with the system timer, not with a
loop count, so that the reading does not depend on the processor speed, and give up after a few milliseconds when no
stick is fitted.

## Game ideas for data packs

Board and card games whose rules would fit our data-driven examples: Go, Hex, mancala, Amazons and hex-grid war games.
Rules of play can be implemented; write the explanatory text ourselves.
