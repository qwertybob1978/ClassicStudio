# Serial links and networks

Cables, UART traps, modems, file transfer protocols, parallel cables and DOS networking. Facts in our own words, from
the two CDs in the [reference overview](README.md): mainly Christian Blum's serial port guide (release 16), the Crynwr
packet driver documents, Ralf Brown's interrupt list and the MCOMM library notes. **(general)** marks background
knowledge that was not checked on the discs. **unverified** marks a value we could not confirm. Check a value against
the data sheet or the standard before you rely on it.

Register table, port addresses and divisors: see [DOS hardware notes](../dos-hardware-notes.md).

## Serial cables between two computers

Check a cable with a meter before you connect it, and check the pin numbers of the other machine in its own manual.

### Pins of a PC serial port

| Signal | DB9 | DB25 |
|---|---|---|
| carrier detect (CD) | 1 | 8 |
| receive (RD) | 2 | 3 |
| transmit (TD) | 3 | 2 |
| data terminal ready (DTR) | 4 | 20 |
| ground | 5 | 7 |
| data set ready (DSR) | 6 | 6 |
| request to send (RTS) | 7 | 4 |
| clear to send (CTS) | 8 | 5 |
| ring indicator (RI) | 9 | 22 |

DB25 pin 1 is protective ground (the screen). Do not use it as signal ground. A modem is wired straight (pin to pin);
two computers need a null modem.

### Full null modem (7 wires, hardware handshake)

Both ends female. DB9 numbers:

| One end | Other end |
|---|---|
| 5 | 5 |
| 3 (TD) | 2 (RD) |
| 2 (RD) | 3 (TD) |
| 7 (RTS) | 8 (CTS) |
| 8 (CTS) | 7 (RTS) |
| 6 (DSR) | 4 (DTR) |
| 4 (DTR) | 6 (DSR) |

### Three wire cable with loop backs

Cross TD and RD and join the grounds. At **each** end join RTS, CTS and CD together (DB9 7, 8, 1; DB25 4, 5, 8), and DTR
to DSR (DB9 4, 6; DB25 20, 6). Software that waits for the handshake lines then carries on, but there is no real flow
control: use XON/XOFF or acknowledge blocks in your protocol.

A PC to PC link of this kind runs up to 115,200 baud over a few metres.

### Levels and length

A 1 bit ("mark", also the idle line) is -3 to -15 V; a 0 bit ("space") is +3 to +15 V. A character is one start bit,
data bits (lowest first), an optional parity bit and the stop bits.

The official RS-232 limit is 50 ft (15 m). Blum's guide quotes much longer runs at low speed (about 250 ft at 9600) and
one user's 30 m at 115,200. Treat these as luck, not as a design value.

## Timing

With 8 data bits, no parity, 1 stop bit, one byte takes 10 bit times.

| Baud | Bytes per second | One byte | 16 bytes |
|---|---|---|---|
| 1200 | 120 | 8.3 ms | 133 ms |
| 9600 | 960 | 1.04 ms | 17 ms |
| 19200 | 1920 | 521 us | 8.3 ms |
| 57600 | 5760 | 174 us | 2.8 ms |
| 115200 | 11520 | 87 us | 1.4 ms |

At 115,200 a chip without a FIFO must be served within 87 us, or a byte is lost. On a 4.77 MHz XT that is only a few
dozen instructions.

## UART chips

| Chip | Scratch register | FIFO | Note |
|---|---|---|---|
| 8250, 8250-B | usually none | none | several interrupt bugs; old XT machines |
| 16450, 8250A | yes (16450) | none | one byte of receive buffer |
| 16550 | yes | broken | switch the FIFO off |
| 16550A, AF, AFN | yes | 16 bytes each way | AFN is the best; AF can lose a byte on transmit |

### Which chip is it

1. Set loop back (bit 4 of port +4) and check that port +6 follows the low bits of port +4. If not, there is no UART.
2. Write 55h, then AAh to the scratch register (+7) and read back. If it fails: 8250.
3. Write 01h to +2, then read +2. Bits 7 and 6 both set: 16550A. Only bit 7: 16550. Neither: 16450.
4. Restore what you changed.

Do not use the scratch register for your own data: some multiport and RS-485 cards use it.

### FIFO control (write to +2)

| Bit | Meaning |
|---|---|
| 0 | enable the FIFOs |
| 1, 2 | clear receive, clear transmit (the bits clear themselves) |
| 6, 7 | receive trigger: 00 = 1 byte, 01 = 4, 10 = 8, 11 = 14 |

`C7h` = enable, clear, trigger 14. A low trigger costs more interrupts but leaves more room if the processor is late
(trigger 14 leaves 2 bytes). With data below the trigger and about 4 character times of silence, the chip raises a
timeout interrupt (identification `0Ch`), so short packets still arrive.

### Interrupt identification (read +2, low bits)

| Value | Cause (highest priority first) | Cleared by |
|---|---|---|
| `01h` | nothing pending | |
| `06h` | line status (overrun, parity, framing, break) | reading +5 |
| `04h` | received data | reading +0 |
| `0Ch` | FIFO timeout | reading +0 |
| `02h` | transmitter empty | reading +2, or writing +0 |
| `00h` | modem status changed | reading +6 |

Read it once per pass, act, and read again until bit 0 is set. Handle every value, also for sources you did not enable.

Line status (+5): bit 0 data ready, 1 overrun, 2 parity error, 3 framing error, 4 break, 5 transmit holding register
empty, 6 transmitter completely empty, 7 an error is somewhere in the receive FIFO. Reading +5 clears bits 1 to 4, so
keep the value and test all bits from that one read.

## Pitfalls

| Symptom | Cause and remedy |
|---|---|
| No interrupts at all | OUT2 (bit 3 of +4) is clear, or the IRQ is masked at port `21h` |
| Transmit stops now and then | 8250 and 16450 lose transmit interrupts while receiving: check +5 bit 5 there too |
| Wrong interrupt at once (8250) | enable transmit interrupt only when +5 bit 5 is set; bit 6 is unreliable |
| Handler runs for ever, port dies | buffer full and +0 not read: always read, then drop the byte |
| Extra characters | 16550 without "A": disable the FIFO |
| Overrun only during disk access | interrupts held off: use the FIFO, less speed or acknowledged blocks |
| Sender overruns the peer after "stop" | the FIFO ignores CTS and XOFF: with flow control, load only about 3 bytes |
| Bytes `11h` and `13h` vanish | XON/XOFF is on during binary data: turn it off or escape those bytes |
| Program hangs when the cable is out | waits for CTS or "transmitter empty" without a timeout |
| COM3 or COM4 silent | wrong vector: IRQ 4 is interrupt `0Ch`, IRQ 3 is `0Bh`. One driver on CD 1 mixes these up |
| COM1 and COM3 conflict | ISA cards cannot share an IRQ reliably: poll one of them |
| Crash after the program ends | vector, interrupt mask, interrupt enable not restored; also switch the FIFO off again |
| Some Western Digital 16550 chips | at low speed they accept bytes into a full FIFO: offer a "no FIFO" option |

Notes:

- In FIFO mode, bit 5 of +5 means "the transmit FIFO is empty", not "there is room". When it is set, write up to 16
  bytes without testing again.
- The transmit FIFO empty interrupt can come about one character late until two bytes have been in the FIFO together.
- Do not trust the BIOS blindly: the port list at `0040:0000` can miss COM4.
- The BIOS serial service (`INT 14h`) has no receive buffer and a low top speed: it is not usable for a game link
  **(general)**. FOSSIL drivers replace it with a buffered one (function `04h` starts, `05h` stops).

### Flow control

| Kind | How | Use when |
|---|---|---|
| RTS/CTS | drop RTS when your buffer is nearly full; send only while CTS is on | 7 wire cable or modem |
| XON/XOFF | send `13h` to stop the peer, `11h` to resume | text, 3 wire cable |
| Acknowledged blocks | the next block goes only after the answer | any cable, best for your own protocols |

Use two marks: stop the peer at, say, three quarters full, and resume at one quarter.

## Modems (Hayes AT commands)

A command line starts with `AT` and ends with carriage return. To go from data mode back to command mode: at least 1 s
of silence, `+++` within 1 s, 1 s of silence.

| Command | Meaning |
|---|---|
| `ATZ` | reset to the stored settings |
| `AT&F` | factory settings; the variants `&F0` to `&F3` differ between makers |
| `ATDT number`, `ATDP number` | dial with tones, with pulses; `,` waits 2 s, `W` waits for the dial tone |
| `ATA`, `ATH`, `ATO` | answer, hang up, return to data mode |
| `ATS0=1` | answer automatically after 1 ring **(general)** |
| `ATSn=v`, `ATSn?` | write, read a setting register |
| `ATE0`, `ATE1` | echo off, on |
| `ATV0`, `ATV1`, `ATQ1` | numeric answers, word answers, no answers |
| `ATL0` to `ATL3`, `ATM0` to `ATM3` | speaker loudness, speaker mode |
| `ATX0` to `ATX4` | how much the modem checks dial tone and busy tone |
| `AT&C1` | CD follows the carrier |
| `AT&D2` | hang up when DTR drops |
| `AT&K0`, `&K3`, `&K4` | no flow control, RTS/CTS, XON/XOFF (not the same on all modems) |
| `A/` | repeat the last command (no `AT`, no return) |

Usual answers: `OK`, `CONNECT`, `RING`, `NO CARRIER`, `ERROR`, `NO DIALTONE`, `BUSY`, `NO ANSWER` **(general)**. Read
answers with a timeout and match words, not whole lines. Keep the port speed fixed and above the line speed, with
RTS/CTS, when the modem compresses data. For games, turn modem error correction and compression off: they buffer bytes
and add delay **(general)**.

| Standard | Speed (bit/s) |
|---|---|
| V.21 | 300 |
| V.22, V.22bis | 1200, 2400 |
| V.23 | 1200 one way, 75 back |
| V.32, V.32bis | 9600, 14400 |
| V.42, V.42bis | error correction, compression |

## Checksums and CRC

| Name | Polynomial | Start value | Bits reflected | Final XOR | Check | Used by |
|---|---|---|---|---|---|---|
| sum of bytes | add, keep 8 bits | 0 | | | `DDh` | XMODEM |
| CRC-16/XMODEM | `1021h` | 0 | no | 0 | `31C3h` | XMODEM-CRC, YMODEM, ZMODEM |
| CRC-16/CCITT-FALSE | `1021h` | `FFFFh` | no | 0 | `29B1h` | many private protocols |
| CRC-16/X-25 | `1021h` | `FFFFh` | yes | `FFFFh` | `906Eh` | HDLC, X.25 |
| CRC-16/ARC | `8005h` | 0 | yes | 0 | `BB3Dh` | ARC, LHA |
| CRC-32 | `04C11DB7h` | `FFFFFFFFh` | yes | `FFFFFFFFh` | `CBF43926h` | ZIP, Ethernet, ZMODEM-32 |

"Check" is the result for the 9 characters `123456789` (we computed these).

- "CRC-16" alone says nothing. State all five values in your protocol description and test with the check string.
- Ross Williams' CRC guide on CD 1 (`C\SNIPPETS\CRC.TXT`) explains all this well. Its guessed XMODEM entry (reflected
  `8408h`) does not match the XMODEM code on the discs, which is `1021h`, not reflected.
- Two table forms exist. In one, you must feed two zero bytes at the end to finish the CRC; in the other you must not.
  Do not mix the table code of one source with the loop of another.
- A plain sum misses swapped bytes and errors that cancel out. A CRC-16 catches all single and double bit errors (in
  blocks of normal size) and all bursts up to 16 bits.
- CRC-32 table code by Gary S. Brown (`CRC_32.C`) says it may be used without restriction.

## File transfer protocols

| Protocol | Block | Check | File name and size sent | Note |
|---|---|---|---|---|
| XMODEM | 128 | 8-bit sum | no | simplest; stop and wait |
| XMODEM-CRC | 128 | CRC-16 | no | receiver asks with `C` |
| XMODEM-1K | 1024 or 128 | CRC-16 | no | |
| YMODEM | 1024 or 128 | CRC-16 | yes, in block 0 **(general)** | several files **(general)** |
| ZMODEM | streamed, variable | CRC-16 or CRC-32 | yes | resumes, few stops, best choice |
| Kermit | short packets, longer by option | sum or CRC | yes | works on 7-bit and odd links **(general)** |

### XMODEM

| Byte | Name | Meaning |
|---|---|---|
| `01h` | SOH | a 128 byte block follows |
| `02h` | STX | a 1024 byte block follows |
| `04h` | EOT | end of file **(general value)** |
| `06h` | ACK | block good **(general value)** |
| `15h` | NAK | send again; also "start with checksum" |
| `43h` | `C` | "start with CRC" |
| `18h` | CAN | cancel; usually sent twice or more **(general)** |

Block: SOH or STX, block number, 255 minus block number, data, checksum or CRC (high byte first). Numbers start at 1 and
wrap after 255. The last block is padded, usually with `1Ah` **(general)**, so the exact file length is lost.

What the MCOMM receiver does, as a model:

- Send `C` several times; if nothing comes, send `NAK` and use the sum.
- Wait about 5 s for each byte and 10 s for the next block; give up after repeated failures.
- Turn XON/XOFF off and use 8 data bits, no parity, during the transfer.
- Answer the first `EOT` with `NAK`; only a second `EOT` ends the file (line noise can look like one).

Add this yourself: if the previous block number arrives again, your `ACK` was lost. Send `ACK` again and discard the
block **(general)**.

### ZMODEM

- A frame starts with `*` (ZPAD), `18h` (ZDLE) and a type letter: `A` binary with CRC-16, `B` hex, `C` binary with
  CRC-32.
- Data is cut into subpackets. The end letter says what comes next: `h` frame ends, `i` more follows without waiting,
  `j` more follows and an acknowledgement is wanted, `k` wait for the acknowledgement.
- `18h` escapes control bytes that a link might swallow, such as XON, XOFF and itself **(general)**.
- The receiver reports what it can do (full duplex, receive during disk writes, CRC-32) and can ask the sender to
  continue from a file position. This gives error recovery and resume.
- Do not write your own from this page: use Chuck Forsberg's specification and his public domain code. The ZMODEM code
  in MCOMM on CD 2 has restrictions on reuse.

### Kermit

Packets of printable characters: a start mark (`01h`), length, sequence number, type, data and a check. Control and high
bytes are prefixed, so it works through 7-bit links and terminal servers; long packets and windows are options. All of
this is **(general)**: the discs only list MS-DOS Kermit 3.14.

## Games between two machines

Design advice, not from the discs, except where a program is named.

### Framing

A serial line is a byte stream. Bytes get lost and either side can start late, so every message needs a findable start.

| Method | Idea | Cost |
|---|---|---|
| Sync byte, length, data, CRC | scan for the sync byte; on a bad CRC drop one byte and scan again | simple; small |
| SLIP style escaping **(general)** | end `C0h`; data `C0h` = `DBh DCh`, `DBh` = `DBh DDh` | up to 2 times the size |
| Fixed size packets with a pause between | a silence marks the start | wastes time, timer needed |

A good small packet: start mark, type, sequence number, length, data, CRC-16. Limit the length and check it before you
copy. Ignore unknown types. Put a protocol version in the first message.

### Latency and sync

| Model | Send | Needs | Fails when |
|---|---|---|---|
| Lockstep | the inputs of each game tick | same code, data and random seed | states drift apart, or the link stalls |
| Host and client | inputs one way, state the other | more bytes | low speeds with many objects |
| Turn based | the move | almost nothing | never for timing |

- Lockstep: run a few ticks behind your own input; send a checksum of the game state now and then to catch drift.
- Doom's network interface (CD 2, `NET\IPXSRC`) can repeat one input set for 2 to 5 ticks on slow links and can put a
  backup of the previous input into every packet, so one lost packet costs no wait.
- A 6 byte packet at 9600 baud takes about 6 ms. A 100 byte packet takes over 100 ms: too slow for every frame.
- Choose the host by a random number exchanged at the start, so both sides run the same menu.
- Show "waiting for the other player" after a timeout and let the player quit.

## Parallel port cables

A normal PC parallel port sends 8 bits and receives only 5 status lines, so two PCs exchange 4 bits at a time (LapLink,
InterLnk and the PLIP packet driver use this cable). DB25 **male** at both ends.

| One end | Other end | Read as, on port base+1 |
|---|---|---|
| 2 (D0) | 15 | bit 3 |
| 3 (D1) | 13 | bit 4 |
| 4 (D2) | 12 | bit 5 |
| 5 (D3) | 10 | bit 6 |
| 6 (D4) | 11 | bit 7, inverted |
| 25 (ground) | 25 | |

The wires also run the other way (15 to 2, 13 to 3, 12 to 4, 10 to 5, 11 to 6). The PLIP cable adds 1-1, 14-14, 16-16
and 17-17. Never use a printer cable or a straight DB25 cable, and connect with both machines off.

Registers: base+0 data out, base+1 status in, base+2 control. Usual bases are `378h`, `278h` and `3BCh`; the BIOS lists
them at `0040:0008`.

The handshake of Ian Gay's `PPORT` library (CD 2, `NET\PPORT`):

1. All lines 0. D4 is the sender's "sync" signal.
2. Sender puts the low nibble on D0 to D3 and raises D4. Receiver reads, then raises its own D4.
3. Sender puts the high nibble on D0 to D3 and drops D4. Receiver reads, then drops its D4.
4. Read the port a second time after sync changes: sync can settle before the data does.
5. A block is the count (sent twice), the data and a 16-bit sum. That sum skips an odd last byte: do better.

Its timeouts are loop counts, so they depend on the processor speed. Use the timer. The library is free for personal and
non-profit use only.

## Networks on DOS

| Layer | What it gives | Good for |
|---|---|---|
| IPX | datagrams on a LAN; no delivery promise | LAN games |
| NetBIOS | names, datagrams and reliable sessions | games or tools on any network that offers it |
| Packet driver | raw frames of one network card | your own protocol or a TCP/IP stack |
| TCP/IP library | UDP and TCP | internet, modern hosts |

### IPX

| Step | How |
|---|---|
| Find it | `INT 2Fh`, `AX=7A00h`; `AL=FFh` means present, `ES:DI` is a far entry point |
| Call it | the far entry, or `INT 7Ah` on NetWare; function number in `BX` |
| Open, close a socket | `BX=0`, `BX=1`; socket number in `DX`, high byte first |
| Find the next hop | `BX=2` (needed across routers) |
| Send, listen | `BX=3`, `BX=4`; `ES:SI` points to an event control block (ECB) |
| Own network and node address | `BX=9`; 4 byte network, 6 byte node |
| Give the driver time when polling | `BX=0Ah` |

- Each send and receive needs an ECB and a 30 byte header: checksum, length, hop count, type, destination and source
  (network, node, socket). Header numbers are high byte first; ECB lengths are low byte first.
- Post several listen ECBs before the first send, and post each again after use. Doom uses one for sending and nine for
  listening. A packet with no waiting ECB is lost.
- The "in use" byte of the ECB is 0 when the driver has finished. Do not reuse a buffer before that.
- Node `FF FF FF FF FF FF` is broadcast: use it to find players.
- Keep data under about 546 bytes, so that routers pass it (**unverified**).
- Close sockets on every exit path: the driver keeps pointers into your memory.
- Doom uses socket `869Ch`. Pick your own number for your own game.

### NetBIOS

Called through `INT 5Ch` with `ES:BX` pointing to a network control block (NCB). The result byte is 0 for success.

| Command | Meaning |
|---|---|
| `30h`, `36h`, `31h` | add own name, add group name, delete name |
| `10h`, `11h`, `12h` | call, listen for a call, hang up |
| `14h`, `15h` | send, receive on a session |
| `20h`, `21h` | send, receive a datagram |
| `22h`, `23h` | send, receive a broadcast |
| `32h`, `33h`, `35h` | reset, adapter status, cancel |

NCB: command (byte 0), result (1), session number (2), name number (3), buffer pointer (4), length (8), remote name
(`0Ah`, 16 bytes), own name (`1Ah`, 16 bytes), receive and send timeouts (`2Ah`, `2Bh`, units of 0.5 s), completion
routine (`2Ch`), adapter number (`30h`), completion state (`31h`). Common results: `05h` timeout, `0Dh` name exists,
`14h` nobody answered, `16h` duplicate name.

### Packet drivers

A small resident driver for one network card with a common interface (FTP Software specification). It lives on a
software interrupt from `60h` to `80h`. Find it by searching those vectors for the text `PKT DRVR` just after the first
3 bytes of the handler.

| AH | Function |
|---|---|
| 1 (with AL = `FFh`) | driver information: class, type, name |
| 2 | ask for one frame type; you give a receive routine and get a handle |
| 3 | release the handle |
| 4 | send a complete frame, headers included |

| Class | Network |
|---|---|
| 1 | Ethernet |
| 3 | Token Ring |
| 6 | serial line (SLIP) |
| 8 | ARCnet |
| 11 | Ethernet with 802.2 headers |

- The receive routine is called twice: `AX=0` asks for a buffer of `CX` bytes (return `0:0` to drop the frame), `AX=1`
  says the copy is done. It runs at interrupt time.
- The Ethernet type field is high byte first.
- Release every handle before the program ends, or the next frame calls freed memory.
- `IPXPKT` offers the packet driver interface on top of IPX; `PLIP` offers it over the parallel cable.
- The Crynwr drivers are GPL: use them, do not copy their source into our code.

### TCP/IP

Waterloo TCP (`WATTCP`, CD 2) is a C library that works over an Ethernet class packet driver. SLIP drivers that pretend
to be Ethernet let it run over a serial line.

| Item | Detail |
|---|---|
| Configuration | BOOTP, or `WATTCP.CFG` with `MY_IP`, `NETMASK`, `GATEWAY`, `NAMESERVER` |
| Tuning | `SOCKDELAY` (timeout), `MSS` (segment size) |
| Calls | `sock_init` first; open, `sock_wait_established`, then call `tcp_tick` often in your loop |
| Licence | copyright of Erick Engelke and others: read it before use; reference only for us |

It has no interrupt-driven magic: a program that stops calling the library stops answering. For a new project, look at
its maintained successors (Watt-32) and at mTCP **(general)**.

## Where the code is

| Path | What | Terms as found |
|---|---|---|
| CD 1 `C\SNIPPETS\SERIAL.C` | interrupt driven UART driver | public domain |
| CD 1 `C\SNIPPETS\MODEMIO.C` | serial driver with XON/XOFF, RTS/CTS | public domain; has the faults above |
| CD 1 `C\SNIPPETS\CRC*.C`, `CHECKSUM.C` | CRC-16, CRC-32, sum | per file; check each header |
| CD 1 `ASM\80X0393\UART_TUT.FAQ` | short UART tutorial | not checked |
| CD 2 `FAQ\SERPORT.16` | full serial port guide with sources | copyright, no commercial copying |
| CD 2 `NET\ASYNLIB2` | small assembler serial library, no 16550 support | public domain unless marked |
| CD 2 `NET\MCOMM600` | serial library, XMODEM and ZMODEM | shareware, restricted |
| CD 2 `NET\PPORT` | parallel cable transfer | personal and non-profit use |
| CD 2 `NET\IPXSRC` | IPX driver of Doom | id Software copyright; ideas only |
| CD 2 `NET\WATTCP` | TCP/IP | see above |
| CD 2 `PACKETD\PKTD11*` | packet drivers and specification | GPL (drivers) |
| CD 2 `SPECS\NULCABLE` | serial and parallel cable wiring | not stated |
