# PC timer, speaker, keyboard, mouse and other input

Facts for DOS programs. "Unverified" means the old sources did not confirm the value, or did not agree. Check such a
value on an emulator and on real hardware. Serial ports, sound cards and the short game port summary are in the
[DOS hardware notes](../dos-hardware-notes.md).

## The interval timer (8253/8254)

Input clock 1,193,181 Hz. Ports `40h` to `42h` are the three counters, `43h` the control byte. The PC and XT have the
8253, the AT and later the 8254.

| Channel | Used for |
|---|---|
| 0 | the system clock, IRQ 0 (interrupt 8), 18.2 times a second |
| 1 | memory refresh (about every 15 microseconds): leave it alone |
| 2 | the speaker |

Control byte: bits 7-6 channel, bits 5-4 access (0 latch, 1 low byte, 2 high byte, 3 low then high), bits 3-1 mode,
bit 0 BCD. A count of 0 means 65536, the slowest rate.

| Mode | Name | Use |
|---|---|---|
| 0 | interrupt on terminal count | one delay, speaker sample pulses |
| 1 | programmable one-shot | needs a gate signal |
| 2 | rate generator | a steady interrupt, exact time reading |
| 3 | square wave | tones; the BIOS uses it for channel 0 |
| 4, 5 | software and hardware strobe | rarely used |

- Usual control bytes: `34h` (channel 0, mode 2), `36h` (channel 0, mode 3), `B6h` (channel 2, mode 3).
- The 8254 only: a read-back command (bits 7-6 = 11) latches the count and the status of several counters.
- **A faster game timer:** load channel 0 with `1193181 / rate`. In your handler add that divisor to a running total.
  Each time the total reaches 65536, subtract 65536 and call the old handler; otherwise send end of interrupt yourself.
  The clock of the day stays right. Restore the rate (count 0) and the vector before the program ends.
- Do not also send end of interrupt when you call the old handler: it sends its own.
- **Fine time measurement:** latch channel 0 (control byte 0), read low then high byte, and combine with the BIOS tick
  count. The counter counts down.
- In mode 3 the counter goes down by 2 and runs through its range twice for each tick. For fine timing set mode 2 first.
- The counter can wrap before the tick count has been updated. Read the tick count before and after, and repeat if it
  changed. With interrupts off, also check for a waiting IRQ 0 in the interrupt controller.

## Delays and waiting

| Way | Resolution | Notes |
|---|---|---|
| BIOS tick count at `0040:006Ch` | 55 ms | simple; interrupts must be on; goes back to 0 at midnight |
| `INT 15h AH=86h`, `CX:DX` microseconds | 976 microseconds | AT and later |
| `INT 15h AH=83h`, `CX:DX`, `ES:BX` | 977 microseconds | returns at once; sets bit 7 of the flag byte; `AL=1` cancels |
| count changes of bit 4 of port `61h` | about 15 microseconds | AT and later; the bit toggles at each memory refresh |
| read timer channel 0 | 0.84 microseconds | works on every PC |
| real time clock periodic interrupt | 976 microseconds by default | AT and later, IRQ 8 |

- Do not time with an empty loop: its length depends on the processor, the cache and the "turbo" switch.
- A millisecond timer: run channel 0 at 1000 Hz and pass every 18.2 Hz step on to the BIOS as above.
- To follow the screen, wait for bit 3 of port `3DAh` (colour adapters; vertical retrace). A timer set to fire just
  before the next retrace saves the waiting.

## Real time clock and CMOS memory

AT and later. Write the register number to port `70h`, then read or write port `71h`. Bit 7 of port `70h` set
disables the non-maskable interrupt, so keep it clear in normal use. Always follow a write to `70h` with an access to
`71h`. Allow a short pause between the two.

| Register | Content |
|---|---|
| `00h`, `02h`, `04h` | seconds, minutes, hours |
| `01h`, `03h`, `05h` | alarm seconds, minutes, hours |
| `06h` to `09h` | day of week, day of month, month, year (two digits) |
| `0Ah` | status A: bit 7 update in progress, bits 6-4 time base, bits 3-0 periodic rate |
| `0Bh` | status B: bit 7 stop updates, 6 periodic int, 5 alarm int, 4 update int, 3 square wave, 2 binary, 1 24-hour |
| `0Ch` | status C: what caused the interrupt (bit 7 any, 6 periodic, 5 alarm, 4 update) |
| `0Dh` | status D: bit 7 set when the battery kept the memory |
| `0Eh` | diagnostic byte: power lost, bad checksum, wrong configuration or time found at start up |
| `0Fh` | shutdown byte: tells the BIOS why the processor was reset |
| `10h`, `12h` | floppy drive types, hard disk types |
| `14h` | equipment byte |
| `15h`-`16h`, `17h`-`18h` | base memory and extended memory in KB, low byte first |
| `2Eh`-`2Fh` | checksum of registers `10h` to `20h` |
| `32h` | century, BCD |

- Values are BCD and the clock is in 24-hour form by default. Status B says otherwise if it was changed.
- Read the time only when bit 7 of status A is 0. Reading twice until both readings match is safer.
- Periodic rate (status A bits 3-0, values 3 to 15): `32768 >> (rate - 1)` Hz. 3 is 8192 Hz, 6 (default) 1024 Hz,
  15 is 2 Hz.
- For the periodic interrupt hook interrupt `70h`, set bit 6 of status B, and unmask IRQ 8 (and IRQ 2). Read status C in
  the handler, or no more interrupts arrive. Send end of interrupt to both controllers.

### BIOS clock calls (`INT 1Ah`)

| `AH` | Does | Registers |
|---|---|---|
| 0 | read tick count | `CX:DX` ticks since midnight, `AL` not 0 if midnight passed |
| 1 | set tick count | `CX:DX` |
| 2, 3 | read, set clock time | `CH` hours, `CL` minutes, `DH` seconds (BCD), `DL` daylight saving; carry set on error |
| 4, 5 | read, set clock date | `CH` century, `CL` year, `DH` month, `DL` day (BCD) |
| 6, 7 | set, cancel alarm | time as for 3; the alarm calls interrupt `4Ah` |

- A day has 1,573,040 ticks (`1800B0h`). The midnight mark is only a flag, not a counter: if two midnights pass with no
  clock call from DOS, a day is lost.
- The alarm is a time of day, not a delay.

## The speaker

Port `61h`: bit 0 connects the speaker to timer channel 2, bit 1 enables the sound. For a tone write `B6h` to `43h`, the
divisor `1193181 / frequency` to `42h` (low, high), then set bits 0 and 1. Clear both to stop. Keep the other bits of
port `61h` as they were.

With bit 0 clear, bit 1 drives the cone directly. Very short one-shot pulses from channel 2 in mode 0, one for each
sample at a high timer rate, give rough digital sound from the speaker, at a high cost in processor time.

## Interrupt controller (8259 PIC)

The PC and XT have one controller at `20h`-`21h`. The AT adds a second at `A0h`-`A1h`, joined to IRQ 2 of the first.

| IRQ | Vector | Usual use |
|---|---|---|
| 0 | `08h` | timer |
| 1 | `09h` | keyboard |
| 2 | `0Ah` | the second controller (AT) |
| 3 | `0Bh` | COM2, COM4 |
| 4 | `0Ch` | COM1, COM3 |
| 5 | `0Dh` | hard disk (XT), second parallel port, sound card |
| 6 | `0Eh` | floppy disk |
| 7 | `0Fh` | parallel port; also false interrupts |
| 8 | `70h` | real time clock |
| 9 to 11 | `71h`-`73h` | free; IRQ 9 takes the place of the old IRQ 2 |
| 12 | `74h` | PS/2 mouse |
| 13 | `75h` | maths coprocessor |
| 14 | `76h` | hard disk |
| 15 | `77h` | free or second disk channel |

| Action | How |
|---|---|
| mask an IRQ | set its bit in port `21h` (IRQ 0-7) or `A1h` (IRQ 8-15); read, change, write |
| end of interrupt | `20h` to port `20h`; for IRQ 8 to 15 to `A0h` first, then `20h` |
| end of one level only | `60h + level` |
| see waiting requests | write `0Ah` to port `20h`, then read it |
| see requests in service | write `0Bh` to port `20h`, then read it |

- Priority goes from IRQ 0 (highest) down, with 8 to 15 in the place of 2. Without end of interrupt, this level and all
  lower ones stay blocked.
- A false IRQ 7 or 15 can appear after noise. If bit 7 of the in-service register is clear, do not send end of interrupt
  (for a false IRQ 15 send it to the first controller only).
- The PC and AT trigger on a signal edge; PS/2 machines on a level, so a level can be shared there.

## Writing an interrupt handler

- Get and set vectors with `INT 21h`, `AH=35h` and `AH=25h`.
- Save all registers you use, and load your own `DS`. End with `IRET`, or jump to the old handler.
- Keep it short. The BIOS timer handler takes about 0.1 ms, the keyboard one 0.5 ms or more.
- Do not call DOS: it is not re-entrant. Set a flag and do the work in the main program. A resident program may use DOS
  only when the "DOS busy" byte (address from `INT 21h AH=34h`) and the critical error byte just before it (DOS 3 and
  later) are both 0, or from the DOS idle interrupt `28h`.
- For work at each tick you can hook `1Ch`, which the BIOS timer handler calls.
- A handler that only executes `IRET` for a hardware IRQ blocks the controller: send end of interrupt. To switch a
  device off, mask its IRQ instead.
- Restore every vector and mask before the program ends, also on Ctrl-Break and errors. If another program hooked the
  vector after you, do not put the old value back and leave memory.

## Keyboard

Each press or release raises IRQ 1 (interrupt 9); the scan code is at port `60h`. Bit 7 set means released. A handler
that does not call the BIOS one must send `20h` to port `20h`. On the PC and XT it must also acknowledge the keyboard:
set bit 7 of port `61h`, then restore the port.

- `E0h` comes before an extended key: right Ctrl and Alt, the separate cursor keys.
- Print Screen sends two extended codes (`E0 2A E0 37`). With Shift or Ctrl held it sends only `E0 37`; with Alt it
  sends `54h`.
- Pause sends `E1 1D 45 E1 9D C5` at once, nothing on release, and does not repeat. Ctrl+Break sends `E0 46 E0 C6`.
- The grey cursor keys and keypad `/` can send extra false shift codes (`E0 2A`, `E0 AA`, `E0 36`, `E0 B6`), depending
  on Shift and Num Lock. Ignore them.
- A held key repeats its press code. The keyboard holds up to 16 bytes while interrupts are off.
- For games keep a table of 128 "is down" flags. Then several keys can be held at once, which the BIOS cannot tell you.
  Some key combinations still do not register, because of the keyboard's wiring.
- Always restore the old handler. A key released while the BIOS handler is out stays "held" for the next program.

### Scan codes (set 1, hexadecimal; the key names are for a US keyboard)

| Codes | Keys |
|---|---|
| `01` | Esc |
| `02`-`0B` | 1 2 3 4 5 6 7 8 9 0 |
| `0C`-`0F` | `-` `=` Backspace Tab |
| `10`-`19` | Q W E R T Y U I O P |
| `1A`-`1D` | `[` `]` Enter, left Ctrl |
| `1E`-`26` | A S D F G H J K L |
| `27`-`29` | `;` `'` grave accent |
| `2A`, `2B` | left Shift, `\` |
| `2C`-`35` | Z X C V B N M `,` `.` `/` |
| `36`-`3A` | right Shift, keypad `*`, left Alt, Space, Caps Lock |
| `3B`-`44` | F1 to F10 |
| `45`, `46` | Num Lock, Scroll Lock |
| `47`-`4A` | keypad 7 8 9 `-` |
| `4B`-`4E` | keypad 4 5 6 `+` |
| `4F`-`53` | keypad 1 2 3 0 `.` |
| `54` | SysRq (Alt+Print Screen) |
| `57`, `58` | F11, F12 |

| After `E0` | Key |
|---|---|
| `1C`, `35` | keypad Enter, keypad `/` |
| `1D`, `38` | right Ctrl, right Alt |
| `47` `48` `49` | Home, Up, Page Up |
| `4B` `4D` | Left, Right |
| `4F` `50` `51` | End, Down, Page Down |
| `52` `53` | Insert, Delete |

### BIOS keyboard calls (`INT 16h`) and data

| `AH` | Does |
|---|---|
| `00h`, `10h` | wait for a key: `AH` scan code, `AL` character (0 for a special key) |
| `01h`, `11h` | is a key waiting: zero flag set when not; the key stays in the buffer |
| `02h`, `12h` | shift flags |
| `03h`, `AL=05h` | repeat delay `BH` (0-3 = 250 to 1000 ms) and rate `BL` (`00h` 30 per second, `1Fh` 2 per second) |
| `05h` | put a key into the buffer: `CH` scan code, `CL` character |

- `10h` to `12h` need an "enhanced" BIOS. They are needed for F11 and F12. Bit 4 of `0040:0096h` set means a 101 key
  keyboard (not reliable on all clones).
- Scan codes of shifted function keys from the BIOS: F1-F10 with Shift `54h`-`5Dh`, Ctrl `5Eh`-`67h`, Alt `68h`-`71h`.
- After the normal BIOS handler, `INT 15h AH=4Fh` lets a program change or drop each scan code (AT and later XT BIOS).

| Address | Content |
|---|---|
| `0040:0017h` | bit 0 right Shift, 1 left Shift, 2 Ctrl, 3 Alt, 4 Scroll, 5 Num, 6 Caps Lock on, 7 Insert on |
| `0040:0018h` | bit 0 left Ctrl, 1 left Alt, 2 SysRq, 3 pause, 4 to 7 Scroll, Num, Caps, Insert key down |
| `0040:001Ah`, `001Ch` | head and tail of the key buffer (equal when empty) |
| `0040:001Eh` | the key buffer, 32 bytes |

### Keyboard controller (8042, AT and later)

| Port | Use |
|---|---|
| `60h` | read: scan code or reply. Write: data for the controller, or a command for the keyboard |
| `64h` read | status: bit 0 byte waiting at `60h`, bit 1 input still full (do not write yet) |
| `64h` write | controller command |

| Controller command | Does |
|---|---|
| `20h`, `60h` | read, write the command byte |
| `AAh`, `ABh` | self test (answer `55h`), keyboard line test (answer 0) |
| `ADh`, `AEh` | disable, enable the keyboard |
| `A7h`, `A8h` | disable, enable the PS/2 mouse line |
| `D0h`, `D1h` | read, write the output port: bit 0 reset line, bit 1 address line A20 |
| `D4h` | send the next data byte to the PS/2 mouse |
| `FEh` | pulse the reset line: restarts the processor |

| Keyboard command (to `60h`) | Does |
|---|---|
| `EDh`, then a byte | lights: bit 0 Scroll, 1 Num, 2 Caps Lock |
| `EEh` | echo, answers `EEh` |
| `F3h`, then a byte | repeat: bits 6-5 delay, bits 4-0 rate |
| `F4h`, `F5h` | start scanning; reset to defaults and stop |
| `FFh` | reset and self test |

- The keyboard answers `FAh` (done) or `FEh` (send again); `AAh` means its self test passed.
- Repeat delay is `(delay + 1) * 250` ms. Time between repeats is `(8 + A) * 2^B * 4.17` ms, where A is bits 2-0 and B
  bits 4-3. The default is 500 ms and 10.9 characters a second.
- The BIOS handler sets the lights from its own flags. A program with its own handler must send `EDh` itself.

## Mouse

The driver is at interrupt `33h`; the function is in `AX`. First check that the vector is not zero and does not point to
a bare `IRET`, then call function 0.

| `AX` | Does | Registers |
|---|---|---|
| `00h` | reset and detect | returns `AX=FFFFh` if present, `BX` number of buttons |
| `01h`, `02h` | show, hide the pointer | counted: each hide needs one show |
| `03h` | position and buttons | `CX` x, `DX` y, `BX` bit 0 left, bit 1 right |
| `04h` | move the pointer | `CX`, `DX` |
| `05h`, `06h` | presses, releases since last call | `BX` button; returns count in `BX`, position in `CX`, `DX` |
| `07h`, `08h` | limit x, y | `CX` lowest, `DX` highest |
| `09h` | graphics pointer shape | `BX`, `CX` hot spot, `ES:DX` 16 words screen mask, then 16 words cursor mask |
| `0Ah` | text pointer | `BX` 0 software (masks in `CX`, `DX`), 1 hardware (scan lines) |
| `0Bh` | movement since last call | `CX`, `DX` signed, in mickeys (about 1/200 inch) |
| `0Ch` | call my routine on events | `CX` event mask, `ES:DX` address |
| `0Fh` | mickeys per 8 pixels | `CX` across (default 8), `DX` down (default 16) |
| `10h` | hide while inside a rectangle | `CX`, `DX`, `SI`, `DI`; function 1 shows again |
| `13h` | double speed threshold | `DX` mickeys a second (default 64) |
| `14h` | swap event routine | as `0Ch`, returns the old mask and address |
| `15h`, `16h`, `17h` | size of, save, restore driver state | `BX` size; buffer at `ES:DX` |
| `1Ah`, `1Bh` | set, get sensitivity | `BX`, `CX`, `DX` |
| `1Dh`, `1Eh` | set, get video page | `BX` |
| `21h` | software reset | like 0 but leaves the hardware alone |
| `24h` | driver version, mouse type, IRQ | |

- Event mask: bit 0 moved, 1 left down, 2 left up, 3 right down, 4 right up.
- The event routine gets `AX` cause, `BX` buttons, `CX`, `DX` position, `SI`, `DI` mickeys, `DS` of the driver. It is
  called far and must return far. Set its own `DS`, and remove it (mask 0, or function 0) before the program ends.
- Coordinates are in a virtual screen. In 320 pixel wide modes such as 13h, x runs 0 to 639: divide by 2.
- Drivers often cannot draw in SVGA modes or Mode X: keep the pointer hidden and draw your own from the position.
- Three button drivers report the middle button in bit 2 of `BX` (unverified).
- Without a driver, PS/2 machines offer a BIOS interface at `INT 15h AH=C2h`: `AL` 0 on or off, 1 reset, 2 sample rate,
  3 resolution, 4 type, 5 initialise, 7 set the handler routine. Bit 2 of the `INT 11h` word says a pointer is fitted.

### Serial mice

| | Microsoft | Mouse Systems |
|---|---|---|
| Line | 1200 baud, 7 data bits, 1 stop bit | 1200 baud, 8 data bits, 1 stop bit |
| Packet | 3 bytes | 5 bytes |
| Power | from RTS and DTR: keep them on | from the RS-232 lines |

- Microsoft byte 1: bit 6 set (use it to stay in step), bit 5 left, bit 4 right (1 is pressed), bits 3-2 top two bits of
  Y, bits 1-0 top two bits of X. Bytes 2 and 3 have bit 6 clear and carry the low six bits of X and Y. Each movement is
  a signed byte; positive Y is down (unverified). One source says 0 means pressed: unverified.
- Mouse Systems byte 1: `10000LMR`, buttons left, middle, right, 0 is pressed. Bytes 2 and 3: signed X and Y, positive Y
  is up. Bytes 4 and 5: probably a second X and Y movement (unverified).

## Joystick (game port)

Port `201h`. Writing any value starts four timers. Bits 0 to 3 (stick A x, A y, B x, B y) read 1 while their timer
runs. Bits 4 to 7 (A button 1, A button 2, B button 1, B button 2) read 0 while pressed.

- Pulse length is about `24.2 + 0.011 * R` microseconds, with R the stick's resistance in ohms (0 to 100 k): about 24
  to 1124 microseconds.
- Time all four bits in one loop, against timer channel 0, not against a loop count. Turn interrupts off for this short
  time, or repeat odd readings. DMA also disturbs the result.
- Wait until all bits are 0 before you start the timers again.
- Give up after a few milliseconds: a missing stick can stay at 1 or at 0 for ever.
- **Is there a port?** `0FFh` before any write usually means none. Bit 12 of the `INT 11h` word is not reliable and has
  no meaning on PS/2.
- **Is there a stick?** Start the timers and check that its bits are 1 and then change to 0. A bit that is always 0 is
  not a stick. A program cannot tell a joystick from a game pad or paddles: ask the user, and let the user override.
- Buttons bounce: ignore changes for a few milliseconds.

### Calibration

1. Ask the player to hold the stick at the top left and press a button; store the readings as minimum.
2. The same at the bottom right for the maximum.
3. Let go of the stick, press again, and store the centre.
4. Reject a result where a maximum is not above its minimum.

- Scale each side of the centre on its own: the centre is often not half way between the ends.
- Keep a dead zone of about 10% around the centre. Clamp readings outside the stored range.
- Readings jitter by a few percent and drift as the machine warms up. Offer "calibrate again" inside the game.
- For four directions only, split each axis into three parts.

### BIOS joystick call (`INT 15h AH=84h`)

`DX=0` returns the buttons in bits 4-7 of `AL`; `DX=1` returns `AX` = A x, `BX` = A y, `CX` = B x, `DX` = B y. Carry is
set when not supported (PC, PCjr, early XT). It is slow, reads one axis after another and can report a missing stick as
a small number. Its unit is about 16 timer clocks, so values are some hundreds at most. Reading the port is better.

### Connector (15 pin socket on the computer)

| Pins | Signal |
|---|---|
| 1, 8, 9, 15 | +5 V |
| 4, 5, 12 | ground |
| 2, 7, 10, 14 | buttons: A1, A2, B1, B2 |
| 3, 6, 11, 13 | axes: A x, A y, B x, B y |

## Other input devices

| Device | How it is read |
|---|---|
| Gravis GamePad | as stick A with only low, middle and high on each axis; four buttons on the four button bits |
| Gravis Analog Pro | stick A; the throttle is on stick B's x axis |
| Paddles | up to four: bits 0-3 positions, bits 4-7 buttons, on the game port |
| Atari style digital sticks | need an adapter: on the game port, or on the parallel port |
| Trackball | looks like a mouse to the program |
| Light pen (CGA, EGA) | `INT 10h AH=04h` |

- GamePad: "turbo" buttons look like a button pressed again and again. With two pads, only two buttons each can be told
  apart.
- A home built multiplexer on the parallel port can read six digital sticks: write a switch number (0 to 15) to the data
  lines, then read two switches from the status lines (bit 5 paper empty, set when closed; bit 7 busy, clear when
  closed).
- Light pen call: `AH` 1 if triggered, `DH`, `DL` character row and column, `BX` pixel column, `CH` or `CX` raster line.
  Accuracy is a few pixels. PS/2 machines do not support it. Mouse functions `0Dh` and `0Eh` let a mouse act as a pen
  (both buttons down is "pen down").

## Ctrl-C, Ctrl-Break and restart

| Vector or call | What happens |
|---|---|
| `INT 1Bh` | called by the keyboard BIOS at Ctrl+Break; DOS uses it to set a flag |
| `INT 23h` | called by DOS when it finds Ctrl-C or the Break flag; the usual action ends the program |
| `INT 21h AX=3300h`, `3301h` | read, set "check for Break in every DOS call" (`DL` 0 or 1) |
| `0040:0071h` bit 7 | the BIOS notes that Ctrl+Break was pressed |

- DOS notices these only inside some of its calls. A program that never calls DOS is not stopped, but one that prints or
  reads keys can end at any time and leave your handlers installed. Hook `23h` (and `1Bh`) early.
- Ctrl+2 and Alt+3 on the keypad act like Ctrl-C.
- DOS puts vectors `23h` and `24h` back when the program ends. It does not restore `1Bh`, `08h` or `09h`.
- An own keyboard handler that does not call the BIOS also stops Ctrl-C, Ctrl+Break and Ctrl+Alt+Del. Give the player
  another way out.
- Restart: write `1234h` to `0040:0072h` for a warm start (no memory test), anything else for a cold one, then jump to
  `FFFF:0000`. Write the disk caches first.

## Critical errors (`INT 24h`)

DOS calls this for errors such as an open drive door, and by default prints "Abort, Retry, Fail?", which spoils a
graphics screen. Install your own handler.

| On entry | Meaning |
|---|---|
| `AH` bit 7 | 0 disk error, 1 other (character device or bad FAT copy) |
| `AH` bit 0 | 0 read, 1 write |
| `AH` bits 2-1 | area: 0 DOS, 1 FAT, 2 directory, 3 data |
| `AH` bits 3, 4, 5 | Fail, Retry, Ignore allowed (DOS 3 and later) |
| `AL` | drive number for disk errors (0 is A:) |
| `DI` low byte | error code |
| `BP:SI` | device driver header |

| Code | Error | Code | Error |
|---|---|---|---|
| `00h` | write protected | `07h` | unknown media |
| `01h` | unknown unit | `08h` | sector not found |
| `02h` | drive not ready | `09h` | printer out of paper |
| `03h` | unknown command | `0Ah` | write fault |
| `04h` | data error (CRC) | `0Bh` | read fault |
| `05h` | bad request length | `0Ch` | general failure |
| `06h` | seek error | | |

- Return with `IRET` and `AL`: 0 ignore, 1 retry, 2 abort, 3 fail. Fail is the good choice: the DOS call then returns an
  error to the program. Keep `SS`, `SP`, `DS`, `ES`, `BX`, `CX`, `DX`.
- Inside the handler only DOS functions `00h` to `0Ch` and `59h` are safe. Draw with the BIOS or directly to the screen.
- Do not end the program from the handler with your interrupts still hooked.

## Which machine is this

### Processor

Test in this order; a later instruction can hang an older processor.

| Test | Result |
|---|---|
| clear FLAGS bits 12-15, read back: still all 1 | 8086, 8088, 80186, 80188, V20 or V30 |
| among those: `PUSH SP` stores the new value of `SP` | 8086, 8088, V20, V30; if not, it is an 80186 or later |
| among those: a shift by `CL = 33` shifts only once | 80186 or 80188 (the count uses 5 bits) |
| set FLAGS bits 12-15 in real mode: they stay 0 | 80286 |
| they can be set | 80386 or later |
| flip EFLAGS bit 18 (keep the stack aligned to 4): it changes | 80486 or later; if not, 80386 |
| flip EFLAGS bit 21: it changes | the `CPUID` instruction exists (Pentium, late 486; not from the discs) |

- NEC V20 or V30: a multiply does not clear the zero flag as an 8086 does.
- 8086 or 8088: the instruction prefetch queue is 6 bytes on the 16 bit bus part and 4 on the 8 bit one. It can be
  measured with self changing code. One old source has these the wrong way round; emulators may not copy the queue.
- From the 80186 up, an unknown instruction raises interrupt 6. You can try an instruction and skip it in the handler.
- 386SX against 386DX has no sure software test (unverified).

### Coprocessor

Run `FNINIT`, then `FNSTSW` into a word preset to `5A5Ah`: a low byte of 0 means a coprocessor answered. Check with
`FNSTCW` that the control word `AND 103Fh` is `003Fh`. On a 386, plus and minus infinity compare equal on an 80287 and
differ on an 80387.

### Machine and equipment

| Source | Gives |
|---|---|
| byte at `F000:FFFE` | model: `FFh` PC, `FEh`/`FBh` XT, `FDh` PCjr, `FCh` AT, `FAh` PS/2 30, `F8h` PS/2 80 |
| `INT 15h AH=C0h` | `ES:BX` table: model, submodel, BIOS revision, feature byte (later machines) |
| `INT 11h` (also `0040:0010h`) | bit 1 FPU, 2 mouse, 4-5 video, 6-7 floppy, 9-11 serial, 12 game, 14-15 printer |
| `INT 12h` | conventional memory in KB |
| `INT 15h AH=88h` | memory above 1 MB in KB (286 and later) |
| `0040:0000h`, `0040:0008h` | addresses of the serial and parallel ports |

- Feature byte bits: 1 Micro Channel, 2 extended BIOS data area, 4 keyboard intercept, 5 real time clock, 6 second
  interrupt controller.
- Clone makers copy the model byte loosely: test for the feature you need, not for the model.
- Test for enhanced keyboard, mouse driver, game port and sound card separately, as described above and on the
  [sound page](pc-sound.md).
