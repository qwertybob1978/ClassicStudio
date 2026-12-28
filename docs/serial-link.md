# Two-machine games over a null-modem cable

Two computers, the same game on both, one player per machine, joined by a serial null-modem cable. No PC, modem or
server is needed. Without a cable the same program plays on one machine as before.

Contents: [play](#play), [games and machines](#games-and-machines), [wiring](#wiring), [emulators](#emulators),
[protocol and library](#protocol-and-library), [progress](#progress).

The wiring below was collected from published pinouts and checked in software only. **Nothing has been tried on real
serial hardware.** Check every connector against your machine's manual, with the power off, before you plug in.

## Play

1. In the IDE choose **New Project**, the machine, and the game entry ending in **two machines** (for example
   *Pong Duel, two machines (graphics)*). Build it.
2. Copy the same build to both machines (for two different machines, build the same game for each of them).
3. Connect the cable with both machines switched off. See [wiring](#wiring).
4. Start the game on both. On the first screen press **H** (host, player 1) on one machine and **J** (join, player 2)
   on the other. **1** or **2** picks the serial port where a machine has two. **S** plays alone.
5. Play starts when both have connected. **Q** cancels the wait.

The link runs at 9600 baud, 8 data bits, no parity, 1 stop bit. If the other machine stops answering for about half a
minute, leaves, runs a different game or the two games no longer agree, the game says so and ends the match.

| Game | Player 1 (host) | Player 2 (join) |
|---|---|---|
| [Pong Duel](games/types/sports/local-multiplayer/pong-duel.md) | left paddle | right paddle |
| [Flip Fields](games/types/board/reversi/flip-fields.md) | dark discs, moves first | light discs |
| [Kiln Circuit](games/types/action/fighting/kiln-circuit.md) | first racer | second racer |
| [Mars Conquest](games/types/strategy/rts/mars-conquest.md) | the legion | the Syndicate, against the host instead of the computer |

The two machines run in lockstep: the game advances only when both have exchanged their input, so it runs at the speed
of the slower machine and the link.

The two-machine Mars Conquest uses the same 48 by 48 maps and 32 units on every machine, and both advance the battle
every fifth frame (alone, the editions use four to six), so any two of the machines
that offer it can play each other. A mismatched pair (another game or game version) is refused on the connect screen
("the other game does not match").

## Games and machines

Offered editions (New Project). "-" means not offered. The Apple II graphics editions have no room left for the link
library, and the text editions of Kiln Circuit are built differently from the others.

| Machine | Serial hardware needed | Pong Duel | Flip Fields | Kiln Circuit | Mars Conquest |
|---|---|---|---|---|---|
| MS-DOS PC | COM1 or COM2 | yes | yes | yes | yes |
| Commodore 64, C64 Ultimate | SwiftLink or Turbo232 compatible cartridge at $DE00 (Ultimate: its ACIA emulation) | yes | yes | graphics only | - (memory) |
| Apple II | Super Serial Card in slot 2 (IIc: modem port) | text only | text only | - | - (memory) |
| Amiga | built-in serial port | yes | yes | yes | yes |
| Atari ST | built-in modem port | yes | yes | yes | yes |
| Macintosh (68k) | modem or printer port | yes | yes | yes | yes |

Which machines and games have actually been run is in [progress](#progress).

### Not covered, and why

| Game or group | Reason |
|---|---|
| Twenty-One Table, Lucky Reels | player against the house; a second player adds nothing without new rules |
| Depot Shift, Cellar Chase, Comet Courier, Ember Ledges, Torchlight Crypt, Crypt Delve, Glass Archive, Bellroot Caravan, Lantern, HCM, Orbit Pinball | single-player puzzle, adventure or score games; two players need new level and game design |
| Harbor Management, Watershed Strategy, Metro Planner, Floodplain Signals | one-player management and planning games; a versus mode needs new rules |
| Touchline Football, Starfall Guard, Canyon Strike, Sunset Circuit, Vector Arena | good candidates, not done: each needs a second player in the game code |

| Machine | Reason |
|---|---|
| Commodore 128 native, Plus/4, VIC-20, PET | no edition yet (Plus/4 and C128 have a driver in `cslink_port.c`, not offered or tested) |
| C64 user port | TTL bit-banged port; the editions use only the ACIA cartridge |
| Atari 8-bit, Oric | driver present, not offered or tested; needs an 850 interface or an ACIA cartridge |
| BBC Micro, Archimedes, MSX, ZX Spectrum, CP/M, TRS-80, Amstrad CPC | no driver yet |
| NES, Master System, Game Boy, Mega Drive, Game Gear, Lynx | no standard UART; needs extra hardware |
| Amiga Workbench windows, dual-screen editions | not offered |

## Wiring

**Read first.**

* RS-232 swings between about -15 V and +15 V (a level below -3 V is a data 1, above +3 V a data 0). The pins of a
  C64 user port, an Atari SIO socket or a bare microcontroller are **5 V TTL**. **Never connect RS-232 to a TTL pin:**
  it can destroy the chip. Use a level shifter (a MAX232 type) in between.
* Amiga DB-25 connectors carry supply voltages (+12 V pin 9, -12 V pin 10) and audio (pins 11 and 18). Use a cable
  that carries only the pins shown here.
* Plug and unplug with the power off.

Every RS-232 machine can use the same idea: cross transmit and receive, cross RTS and CTS, cross DTR to DSR and DCD,
connect the grounds. The 6551 machines (C64 cartridge, Apple II) need CTS asserted by the other side: with a
three-wire cable, loop RTS to CTS on their connector (DE-9: 7-8; DB-25: 4-5) and DTR to DSR and DCD (DE-9: 4-6-1;
DB-25: 20-6-8).

### Connectors

| Machine | Connector on the machine | RxD | TxD | RTS | CTS | DTR | DSR | DCD | Ground |
|---|---|---|---|---|---|---|---|---|---|
| PC, SwiftLink | DE-9 male | 2 | 3 | 7 | 8 | 4 | 6 | 1 | 5 |
| PC with DB-25, Amiga 500 and later, Atari ST | DB-25 male | 3 | 2 | 4 | 5 | 20 | 6 (ST: not connected) | 8 | 7 |
| Apple II Super Serial Card, jumper block on MODEM | DB-25 female | 3 | 2 | 4 | 5 | 20 | 6 | 8 | 7 |
| Apple IIc | DIN-5 female | 4 | 2 | - | - | 1 | 5 | - | 3 |
| Macintosh Plus and later | Mini-DIN-8 female | 5 (RxD-), 8 (RxD+) | 3 (TxD-), 6 (TxD+) | 1 (HSKo) | 2 (HSKi) | - | - | 7 (GPi) | 4 |

The cable ends have the opposite gender of the socket on the machine.

### PC and C64/C128 cartridge: DE-9 to DE-9

A standard "null modem" or "laplink" DE-9 cable.

![DE-9 to DE-9 null modem](images/null-modem-de9-de9.svg)

| Machine A | Machine B |
|---|---|
| 2 RxD | 3 TxD |
| 3 TxD | 2 RxD |
| 7 RTS | 8 CTS |
| 8 CTS | 7 RTS |
| 4 DTR | 6 DSR and 1 DCD |
| 6 DSR and 1 DCD | 4 DTR |
| 5 ground | 5 ground |

### DE-9 to DB-25 (PC or cartridge to Amiga, Atari ST, Apple II)

![DE-9 to DB-25 null modem](images/null-modem-de9-db25.svg)

| DE-9 end | DB-25 end |
|---|---|
| 2 RxD | 2 TxD |
| 3 TxD | 3 RxD |
| 7 RTS | 5 CTS |
| 8 CTS | 4 RTS |
| 4 DTR | 6 DSR and 8 DCD |
| 6 DSR and 1 DCD | 20 DTR |
| 5 ground | 7 ground |

### DB-25 to DB-25 (Amiga, Atari ST, Apple II among themselves)

![DB-25 to DB-25 null modem](images/null-modem-db25-db25.svg)

| Machine A | Machine B |
|---|---|
| 3 RxD | 2 TxD |
| 2 TxD | 3 RxD |
| 4 RTS | 5 CTS |
| 5 CTS | 4 RTS |
| 20 DTR | 6 DSR and 8 DCD |
| 6 DSR and 8 DCD | 20 DTR |
| 7 ground | 7 ground |

### Apple IIc

![Apple IIc to PC](images/null-modem-iic-pc.svg)

Between two IIc: 2 to 4 both ways, 1 to 5 both ways, 3 to 3.

### Macintosh

Two Macintoshes (an Apple printer cable is wired like this):

![Mac to Mac](images/null-modem-mac-mac.svg)

A Macintosh and an RS-232 machine: the Mac's RS-422 transmitter drives TxD- against ground well enough for short
RS-232 cables, and RxD+ is tied to ground. This is the common hobby adapter, not a specified interface; use a real
RS-422 to RS-232 converter for long cables.

![Mac to PC](images/null-modem-mac-pc.svg)

For a DB-25 machine use the same Mac pins with the DB-25 numbers: TxD- to the machine's RxD, RxD- to its TxD, ground
and RxD+ to its ground. The 128K and 512K Macintosh have a DE-9 socket with a different pinout: not covered here.

### C64 user port (not used by the games)

The user port offers a software serial port at **TTL** levels: receive on B and C together, transmit on M, ground on
A or N. The two-machine editions do not drive it. If you wire it for other software, always put a MAX232 type level
shifter between it and any RS-232 port.

### Cross-platform pairs

The protocol does not depend on the machine, so the same game can be played between two different machines (for
example a PC and a C64) with the matching cable above. The two builds must be of the same game and rules version. The
two-machine edition of Mars Conquest therefore uses the same 48 x 48 maps and 32 units on every machine.
See [progress](#progress) for the pairs that were tried; the others are untested.

### Where the pinouts come from

| Connector | Source | Confidence |
|---|---|---|
| DB-25 and DE-9 signals | [Wikipedia RS-232](https://en.wikipedia.org/wiki/RS-232), [Serial port](https://en.wikipedia.org/wiki/Serial_port) | standard |
| SwiftLink DE-9 and its null modem | [CMD SwiftLink-232 manual](http://www.zimmers.net/anonftp/pub/cbm/manuals/cmd/CMD-SwiftLink-232.pdf) | manufacturer |
| Atari ST modem port | [info-coach.fr](https://info-coach.fr/atari/hardware/interfaces.php) | one secondary source |
| Amiga DB-25 | [allpinouts.org](https://allpinouts.org/pinouts/connectors/serial/amiga-serial-25-pin) | secondary; that page contradicts itself on the connector gender and pin 21 |
| Macintosh Mini-DIN-8 | [pinouts.ru](https://old.pinouts.ru/SerialPorts/MacRs422_pinout.shtml), [Apple developer note](https://www.tech-insider.org/mac/research/acrobat/8803-c.pdf) | good |
| Apple IIc DIN-5 | [electrickery.nl](https://electrickery.nl/comp/apple2c/apple2faq/a2pin.html) | secondary |
| Super Serial Card jumper block | [card notes](https://websites.umich.edu/~archive/apple2/misc/hardware/card.ssc.txt) | **not fully verified**: check the DB-25 side against the card's manual |
| C64 user port | [c64-wiki](https://www.c64-wiki.com/wiki/Userport) | secondary |

## Emulators

`tools/NullModem/relay.py` is a null-modem cable on this PC only (127.0.0.1): it joins two TCP ports, or a TCP port
and a program's standard input and output (`exec:`).

    python tools/NullModem/relay.py 6401 6402

| Emulator | Setting |
|---|---|
| DOSBox | `[serial]` `serial1=nullmodem server:127.0.0.1 port:6401 transparent:1` (second one: `port:6402`) |
| VICE (x64sc) | `-acia1 -acia1base 0xde00 -acia1mode 1 -acia1irq 1 -myaciadev 0 -rsdev1 127.0.0.1:6401 -rsdev1baud 9600 +rsdev1ip232` |
| WinUAE | `win32.serial_port=TCP://127.0.0.1:6402` in the configuration; WinUAE listens, so run the relay with `connect:6402`. If the window will be minimized or in the background, also set `win32.iconified_pause=false` and `win32.inactive_pause=false`: a paused machine does not answer |
| AppleWin 1.32 or newer | `-s2 ssc -ssc-tcp-port 6401`, and in the settings file (`-conf <file.ini>`) the section `[Configuration\Slot 2]` with `Card type=2` and `Serial Port Name=TCP`. AppleWin listens, so run the relay with `connect:6401`. It opens the port when the program first uses the card, and listens on all network interfaces, not only 127.0.0.1 |
| QEMU (Macintosh Quadra 800) | `qemu-system-m68k -M q800 -bios <Quadra 800 ROM> -drive file=<System 7.5.5 disk>,format=raw,if=none,id=hd -device scsi-hd,scsi-id=0,drive=hd -serial tcp:127.0.0.1:6401 -serial null -nic none`; the first `-serial` is the modem port |
| Hatari for Linux (on Windows: in WSL) | `tools/NullModem/hatari_serial.py <hatari> --tos <EmuTOS> --harddrive <folder> --auto C:\GAME.PRG` puts the ST's serial port on standard input and output: `relay.py 6401 "exec:wsl.exe --exec python3 /mnt/.../hatari_serial.py ..."` |

Not usable:

| Emulator | Why |
|---|---|
| Hatari for Windows | `--rs232-out <file>` records what the ST sends, but `--rs232-in` never delivers anything (Hatari polls its input with `select()`, which Windows only has for sockets) |
| Mini vMac | no serial port emulation |
| Basilisk II for Windows | the serial ports can only be real or driver-made COM ports, which were not used |
| MAME 0.289, Macintosh Plus | `-modem null_modem -bitb socket...` connects, but the bytes the Macintosh sends arrive garbled (bit 7 lost, bytes merged); the same program is correct in QEMU |

Emulator tests: `tests/ClassicMacIde.Core.Tests/Link/LinkEmulatorTests.cs`. They build test editions of the game
(`#define CSLINK_TEST_ROLE 1` or `2` connect without questions, play a scripted match and write `LINK.LOG`), run two
emulators and require both logs to agree. They pass without doing anything when the compiler or emulator is missing.

| Emulator | What the tests need (environment variables) |
|---|---|
| DOSBox | `WATCOM`, `DOSBOX` |
| VICE | `CC65_HOME`, `VICE_HOME` |
| WinUAE | amiga-gcc in WSL, Amiga Forever |
| Hatari in WSL | `ATARI_GCC_HOME`, `HATARI_LINUX` (a Linux `hatari`, for example unpacked from the Ubuntu package), `ATARI_TOS` |
| QEMU | Retro68 in WSL, `QEMU_M68K`, `MAC_IMAGES_DIR` with `OS_755_2GB.dsk` and the Quadra 800 ROM you own; each Macintosh works on its own 2 GB copy of the disk |
| AppleWin | `CC65_HOME`, `APPLEWIN`, `APPLECOMMANDER`; AppleWin must have been started once by hand, so its first-run licence box is answered |

## Protocol and library

C library in `platforms/link`:

| File | Content |
|---|---|
| `cslink.h`, `cslink.c` | protocol: C89, no heap, 16 bit arithmetic, no hardware access |
| `cslink_port.h`, `cslink_port.c` | serial drivers: MS-DOS 8250, cc65 serial drivers, Amiga Paula, Atari ST TOS, Macintosh Serial Manager |
| `cslink_game.h` | the connect screen and the blocking lockstep step the games use |
| `games/*_link.c` | one wrapper per game (the C++ ones are in `platforms/cpp/link/`); the game's own `main.c` is compiled unchanged as `link_game.h` (Mars has hooks under `MARS_LINK`) |
| `test/cslink_test.c` | host test: lossy and corrupting line, negotiation, desync, version mismatch, cable pull |

A frame is `A5, type, sequence, length, payload, CRC-16/CCITT (low byte first)`. Types: hello `H`, step `S`, repeated
step `R`, alive `A`, bye `B`. The hello carries protocol version, game, game version, role wish, a nonce and the
host's options; the two nonces give a shared random seed and settle roles. In each step both sides send a 16 bit
input and a 16 bit hash of the game state; neither continues without the other's, and different hashes end the link.
A missing frame is sent again after 40 frames; silence for 1800 frames ends the link.

A game uses it so:

```c
#define CSLINK_GAME_ID 9
#include "cslink_game.h"
...
if (link_lobby(0)) {             /* 0: play alone */
    unsigned int theirs;
    while (link_exchange(my_input, state_hash, &theirs)) { /* apply both inputs in host, guest order */ }
    link_report();
}
link_end();
```

RetroBASIC has no statement for the link yet.

## Progress

What has been run, all on one Windows PC over 127.0.0.1. "Pair" means two emulated machines played a scripted match
with the test build and reported the same result.

| Pairing | Pong Duel | Flip Fields | Kiln Circuit | Mars Conquest |
|---|---|---|---|---|
| PC and PC (DOSBox) | pair, text and graphics | pair, text | pair, graphics | pair, graphics |
| C64 and C64 (VICE) | pair, graphics | pair, graphics | pair, graphics | not offered |
| PC and C64 (DOSBox, VICE) | pair, graphics | pair, graphics | pair, graphics | not offered |
| Amiga and Amiga (WinUAE, A1200) | pair, graphics | pair, graphics | pair, graphics | pair, graphics |
| PC and Amiga (DOSBox, WinUAE) | pair, graphics | pair, graphics | pair, graphics | pair, graphics |
| Atari ST and Atari ST (Hatari 2.3.1 in WSL, EmuTOS) | pair, graphics | pair, graphics | pair, graphics | pair, graphics |
| PC and Atari ST | pair, graphics | pair, graphics | pair, graphics | pair, graphics |
| Macintosh and Macintosh (QEMU Quadra 800, System 7.5.5) | pair, graphics | pair, graphics | pair, graphics | pair, graphics |
| PC and Macintosh | pair, graphics | pair, graphics | pair, graphics | pair, graphics |
| Apple II and Apple II (AppleWin, enhanced //e) | pair, text | pair, text | not offered | not offered |
| PC and Apple II | pair, text | pair, text | not offered | not offered |

One run of Flip Fields between two Macintoshes stopped at the connect screen (the hosting machine sent nothing for eight
minutes); the same test passed before and after, and the cause was not found.

Also run: the protocol's host test (lossy and corrupting line, negotiation, desync, version mismatch, cable pull) and
the template and editor tests.

Not tested at all: real serial hardware and cables, the C64 Ultimate as its own target, Turbo232 and SwiftLink
hardware, and the connect screen's key handling (the test builds connect without asking). Of the Macintosh only the
colour Quadra has played: the Plus and SE, and so their 1-bit full-screen graphics, have not played a match. The
Atari ST played in colour (low resolution), not on the monochrome monitor. No Amiga has played an Atari ST, a
Macintosh or an Apple II, and no Commodore 64 has played them either.

Open:

- A match on a Macintosh Plus or SE (no emulator here gives them a working serial port over TCP) and on real machines.
- Two-player modes for the games listed as candidates above, and drivers for the machines without one.
