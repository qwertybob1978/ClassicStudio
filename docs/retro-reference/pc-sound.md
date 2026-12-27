# PC sound hardware

Speaker: see also [timer and input](pc-timer-input.md). Short AdLib notes and the serial port: see
[DOS hardware notes](../dos-hardware-notes.md). Free source code:
[`platforms/dos/reference`](../../platforms/dos/reference/README.md).

"Unverified" means the old sources did not confirm the value, or did not agree. Check such a value on real hardware
or an emulator.

## AdLib (OPL2) and OPL3 FM synthesis

### Ports and timing

| Card | Ports |
|---|---|
| AdLib, and FM on any compatible card | `388h` register number and status, `389h` value |
| Sound Blaster Pro and 16 | base+0/1 first bank (left), base+2/3 second bank (right); base+8/9 as `388h` |
| Pro Audio Spectrum | `388h`-`389h` left, `38Ah`-`38Bh` right |

- The first Sound Blaster Pro has two OPL2 chips (left and right). The second version and the SB16 have one OPL3.
- OPL2: wait 3.3 microseconds after the register number and 23 after the value (6 and 35 reads of the status port).
- OPL3 needs almost no wait. Keeping the OPL2 waits does no harm. Registers cannot be read back.
- To silence and reset: write 0 to all registers (`01h` to `F5h`).

### Detection and timers

| Step | Action |
|---|---|
| 1 | write `60h` to register `04h`, then `80h` (two separate writes): stop and clear the timers |
| 2 | read the status: `status AND E0h` must be 0 |
| 3 | write `FFh` to register `02h`, then `21h` to register `04h`; wait at least 80 microseconds |
| 4 | read the status: `status AND E0h` must be `C0h`; then repeat step 1 |

- OPL3 test (not official): after finding FM, `status AND 06h` is 0 on an OPL3.
- Status bits: 7 a timer ran out, 6 timer 1, 5 timer 2.
- Timer 1 (register `02h`) counts up every 80 microseconds, timer 2 (`03h`) every 320. On AdLib and Sound Blaster do
  not expect an interrupt from them (the sources disagree).
- Register `04h`: bit 7 clear flags, bit 6 mask timer 1, bit 5 mask timer 2, bit 1 start timer 2, bit 0 start timer 1.
- Some Sound Blaster compatible cards fail this test. Let the user set the port too (`BLASTER` variable).

### Register map

| Register | Use |
|---|---|
| `01h` | bit 5 allows waveform select (OPL2 needs it) |
| `08h` | bit 7 speech (sine) mode, bit 6 keyboard split |
| `20h`-`35h` | operator: bit 7 tremolo, 6 vibrato, 5 hold sustain, 4 shorter envelope for high notes, 3-0 multiplier |
| `40h`-`55h` | per operator: bits 7-6 fall with pitch, 5-0 attenuation (0 loudest, `3Fh` softest, 0.75 dB a step) |
| `60h`-`75h` | per operator: high nibble attack, low nibble decay (higher is faster) |
| `80h`-`95h` | per operator: high nibble sustain level (0 loudest), low nibble release (higher is faster) |
| `A0h`-`A8h` | per voice: low 8 bits of the F-number |
| `B0h`-`B8h` | per voice: bit 5 key on, bits 4-2 block (octave), bits 1-0 high bits of the F-number |
| `BDh` | bit 7 deep tremolo (4.8 dB, else 1), 6 deep vibrato (14 cents, else 7), 5 drum mode, 4-0 drum keys |
| `C0h`-`C8h` | per voice: bits 3-1 feedback, bit 0 mode (0 FM, 1 both heard); OPL3: bit 4 left, 5 right |
| `E0h`-`F5h` | per operator: waveform |

- Multiplier values 0 to 15 mean: 1/2, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 12, 12, 15, 15.
- Level falling with pitch, bits 7-6: 0 none, 1 = 3 dB, 2 = 1.5 dB, 3 = 6 dB per octave (one source swaps 1 and 2).
- In FM mode change the loudness with the second operator (the carrier). The first one changes the tone colour.
- Drum keys in `BDh`: bit 4 bass drum, 3 snare, 2 tom-tom, 1 cymbal, 0 hi-hat. Drum mode takes voices 7 to 9, whose
  own key-on bits must stay clear.
- Waveforms: 0 sine, 1 half sine, 2 absolute sine, 3 quarter pulses. OPL3 only: 4 sine in every other period,
  5 the same made absolute, 6 square, 7 derived square.

### Operator offsets

Add the offset to `20h`, `40h`, `60h`, `80h` or `E0h`. Voice registers (`A0h`, `B0h`, `C0h`) use the voice number.

| Voice | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| Operator 1 | 00h | 01h | 02h | 08h | 09h | 0Ah | 10h | 11h | 12h |
| Operator 2 | 03h | 04h | 05h | 0Bh | 0Ch | 0Dh | 13h | 14h | 15h |

### Note frequencies

`F-number = frequency * 2^(20 - block) / 49716`. The same F-number one block higher is one octave higher.
The table is calculated with this formula for block 4. Older tables give values up to 4 lower (A = `241h`).

| Note | C (middle) | C# | D | D# | E | F |
|---|---|---|---|---|---|---|
| Hz | 261.6 | 277.2 | 293.7 | 311.1 | 329.6 | 349.2 |
| F-number | 159h | 16Dh | 183h | 19Ah | 1B3h | 1CCh |

| Note | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|
| Hz | 370.0 | 392.0 | 415.3 | 440.0 | 466.2 | 493.9 |
| F-number | 1E8h | 205h | 223h | 244h | 266h | 28Bh |

### OPL3 extras

- The second bank has voices 9 to 17 (written `1xxh` below), through base+2 and base+3.
- `105h` bit 0 switches OPL3 features on (off after reset): 18 voices, stereo, 8 waveforms, 4-operator voices.
- `104h` bits 0 to 5 join voice pairs into 4-operator voices: 0+3, 1+4, 2+5, 9+12, 10+13, 11+14.
- A 4-operator voice takes pitch and key-on from its first voice. Bit 0 of the two `C0h` registers picks the wiring:

| First, second | Sound (`*` modulates, `+` adds) |
|---|---|
| 0, 0 | 1 * 2 * 3 * 4 |
| 1, 0 | 1 + (2 * 3 * 4) |
| 0, 1 | (1 * 2) + (3 * 4) |
| 1, 1 | 1 + (2 * 3) + 4 |

## Sound Blaster DSP

Ports from the base address (usually `220h`): reset +`6h`, read +`Ah`, write and write status +`Ch`,
data available +`Eh`.

- Reset: 1, wait 3 microseconds, 0; then wait until bit 7 of +`Eh` is set and read `AAh`. Give up after about 100
  tries: there is no card at that port.
- Write: wait until bit 7 of +`Ch` is clear. Read: wait until bit 7 of +`Eh` is set.
- Rate: `40h`, then `256 - 1000000 / rate`.
- Length values are always the count minus 1, low byte first.

| Command | Meaning |
|---|---|
| `10h` value / `20h` | output / read one sample directly (your program keeps the time) |
| `14h` len / `24h` len | 8-bit DMA play / record, one block |
| `48h` len | set the block size for auto-init and high speed |
| `1Ch` / `DAh` | start 8-bit auto-init playback / leave it after the current block (DSP 2.00 up) |
| `90h` / `91h` | high speed playback, auto-init / one block |
| `99h` | high speed recording, one block |
| `74h` / `75h` | 4-bit ADPCM play, without / with a first reference byte (to 12 kHz) |
| `76h` / `77h` | 2.6-bit ADPCM (to 13 kHz) |
| `16h` / `17h` | 2-bit ADPCM (to 11 kHz) |
| `D0h` / `D4h` | pause / continue 8-bit DMA |
| `D1h` / `D3h` | speaker on / off (not needed on the SB16) |
| `E1h` | DSP version: read major, then minor |
| `30h`, `31h`, `38h` | MIDI through the card: read by polling, read by interrupt, write (then the byte) |

| DSP version | Card | Playback |
|---|---|---|
| 1.xx | SB, SB 1.5 | mono to about 23 kHz, one block at a time |
| 2.xx | SB 2.0 | auto-init; high speed mono to 44.1 kHz (needs 2.01: unverified) |
| 3.xx | SB Pro | stereo to 22 kHz each side |
| 4.xx | SB16 | 16 bit, any rate to 44.1 kHz |

### Interrupts

Read +`Eh` once (8 bit) or +`Fh` (16 bit), then send end of interrupt to the PIC (`20h` to port `20h`, and also to
`A0h` for IRQ 8 to 15). Usual IRQs are 2, 5 and 7 (vectors `0Ah`, `0Dh`, `0Fh`). `BLASTER` also gives the type:
T1 SB 1.5, T2 Pro (first), T3 SB 2.0, T4 Pro (second), T6 SB16.

### High speed mode (DSP 2.xx and 3.xx)

- Time constant: the high byte of `65536 - 256000000 / rate` (44100 Hz gives `E9h`).
- Order: speaker on, `40h`, DMA controller, `48h` and length, then `90h` or `91h`.
- The DSP takes no commands while it runs. Reset the DSP to stop it.

### Sound Blaster Pro

Mixer: register number to base+`4h`, value at base+`5h`. Volume registers hold left in the high nibble,
right in the low.

| Register | Use |
|---|---|
| 00h | write anything to reset the mixer |
| 04h / 22h / 26h | volume of digital sound / master / FM |
| 28h / 2Eh / 0Ah | volume of CD / line in / microphone (3 bits) |
| 0Ch | input: bits 2-1 source (1 CD, 3 line, else microphone), bits 5-3 filter |
| 0Eh | output: bit 1 stereo, bit 5 bypass the output filter |

Stereo sends two bytes per sample, left first, on the one 8-bit DMA channel. The time constant is for twice the
sample rate, so use high speed mode above about 11 kHz per side. So that the sides are not swapped, one known driver
first sets stereo and plays one silent byte with `14h`, waits for the interrupt, and only then starts the real block.

### Sound Blaster 16 (DSP 4.xx)

- Rate in Hz: `41h`, high byte, low byte. No time constant.
- Start: command, mode byte, then length as **samples** minus 1.

| Command | Meaning | Mode byte | Format |
|---|---|---|---|
| `B6h` | 16-bit auto-init playback, FIFO on | `10h` mono, `30h` stereo | signed |
| `C6h` | 8-bit auto-init playback, FIFO on | `00h` mono, `20h` stereo | unsigned |

- `D9h` leaves 16-bit auto-init (`DAh` for 8 bit). `D5h` and `D6h` pause and continue 16 bit (unverified).
- 16-bit sound uses the second DMA channel (`H5` in `BLASTER`, a channel from 5 to 7).
- Mixer registers `80h` and `81h` report the IRQ and DMA settings, and the SB16 volume registers start at `30h`
  (both unverified).

## DMA controller (ISA)

A transfer cannot cross a 64 KB physical boundary (128 KB on a 16-bit channel), and the count is the length minus 1.
The physical address is `segment * 16 + offset`: page = bits 16 and up.

| Channel | 0 | 1 | 2 | 3 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| Page | 87h | 83h | 81h | 82h | 8Bh | 89h | 8Ah |
| Address | 00h | 02h | 04h | 06h | C4h | C8h | CCh |
| Count | 01h | 03h | 05h | 07h | C6h | CAh | CEh |

| Controller | Mask | Mode | Clear byte pointer |
|---|---|---|---|
| channels 0 to 3 | 0Ah | 0Bh | 0Ch |
| channels 4 to 7 (4 links the two chips) | D4h | D6h | D8h |

To program a channel (`n` = channel number AND 3):

1. Write `4 + n` to the mask port.
2. Write 0 to the clear byte pointer port.
3. Write the mode.
4. Write the address, low then high, and the count, low then high.
5. Write the page.
6. Write `n` to the mask port. Then start the device.

| Mode (add `n`) | Meaning |
|---|---|
| 48h | memory to device, single transfer, one block |
| 58h | the same with auto-init: starts again at the beginning, without end |
| 44h / 54h | device to memory, one block / auto-init |

On channels 5 to 7 the address register holds `physical address / 2` (low 16 bits), the count is in words, and the
page register still gets the physical address shifted right by 16. One old mixing library shifts by 17 here: wrong.

To get a buffer that does not cross a boundary, allocate twice its size and use the half that does not cross.

## Mixing several samples

A double buffer with auto-init DMA gives sound without clicks:

1. Make a buffer of two blocks. Program the DMA for the whole buffer in auto-init mode.
2. Give the card a block size of **half** the buffer, so it interrupts after each half.
3. In the handler, fill the half that has just been played, while the card plays the other one.

- Add the voices into a 16-bit buffer, then convert. With 8-bit signed samples and 8 voices the sum needs 11 bits:
  shift left 5 for 16-bit output. For 8-bit output take the high byte and add `80h` (unsigned).
- Or clip the sum, which keeps single sounds louder.
- One example: 8 voices at 22050 Hz, blocks of 256 samples (about 12 ms of delay per block), samples kept in XMS.
- A shorter block reacts faster but interrupts more often.
- On a DSP 1.xx there is no auto-init: start the next block first in the handler, then mix. A short gap can be heard.
- Store all samples at the mixing rate and in one format, so that the handler only adds.

## Game Blaster (CMS)

Two chips of six voices each. Voices 1 to 6: register number to base+1, value to base+0; voices 7 to 12: base+3 and
base+2.

| Register | Use |
|---|---|
| 00h to 05h | volume: low nibble left, high nibble right |
| 08h to 0Dh | note: A 3, A# 31, B 58, C 83, C# 107, D 130, D# 151, E 172, F 191, F# 209, G 226, G# 242 |
| 10h to 12h | octave, two voices per register |
| 14h | tone enable, one bit per voice |
| 15h | noise enable |
| 1Ch | 02h reset all, 01h enable sound |

## Gravis UltraSound

Samples are loaded once into the card's memory (256 KB to 1 MB) and played by up to 32 voices with their own rate,
volume, pan and loop. The card mixes them. `ULTRASND=base,play DMA,record DMA,card IRQ,MIDI IRQ`.

### Ports (base `220h`: `2X6h` is `226h`, `3X3h` is `323h`)

| Port | Use |
|---|---|
| 2X0h | mix control: bit 0 line in off, bit 1 output off, bit 2 microphone on, bit 3 enable IRQ and DMA latches |
| 2X6h | interrupt status: bit 0/1 MIDI send/receive, 2/3 timer 1/2, 5 voice end, 6 volume ramp, 7 DMA end |
| 2X8h, 2X9h | timer control and data, used like the AdLib timers |
| 2XBh | IRQ latch (bit 6 of `2X0h` set) or DMA latch (clear); must be the very next write |
| 3X0h, 3X1h | MIDI control/status and data (behaves like a 6850 UART) |
| 3X2h | voice number |
| 3X3h | register number |
| 3X4h, 3X5h | data: a word at `3X4h`, a byte at `3X5h` |
| 3X7h | card memory data |

- Latch values. IRQ: 1=2, 2=5, 3=3, 4=7, 5=11, 6=12, 7=15; bits 0-2 card, 3-5 MIDI. DMA: 1=1, 2=3, 3=5, 4=6, 5=7;
  bits 0-2 play, 3-5 record. To share one line, leave the second field 0 and set bit 6.

### Global registers

| Register | Use |
|---|---|
| 41h | DMA control: 0 start, 1 record from card, 2 16-bit channel, 3-4 speed, 5 IRQ, 6 16-bit data, 7 invert top bit |
| 42h | DMA card address / 16 |
| 43h, 44h | card memory address: low 16 bits, high 4 bits |
| 45h, 46h, 47h | timer control (bit 2 timer 1, bit 3 timer 2), counts (80 and 320 microseconds) |
| 48h, 49h | recording rate `9878400 / (16 * (value + 2))`, recording control |
| 4Ch | reset: bit 0 run, bit 1 output on, bit 2 interrupts; write 0, wait, 1, wait, then 7 |

To find a card, write two values to its memory at each candidate base (`210h` to `260h` and up) and read them back.
The same trick finds the memory size in 256 KB steps.

### Voice registers (add `80h` to read)

| Register | Size | Use |
|---|---|---|
| 0h | 8 | voice control: 0 stopped, 1 stop, 2 16-bit data, 3 loop, 4 ping-pong, 5 IRQ at end, 6 backwards, 7 IRQ |
| 1h | 16 | frequency: bits 15-10 whole part, 9-1 fraction |
| 2h, 3h | 16 | loop start: high, low |
| 4h, 5h | 16 | end: high, low |
| 6h | 8 | volume ramp speed |
| 7h, 8h | 8 | ramp start and end (top 8 bits of a volume) |
| 9h | 16 | current volume in bits 15-4: 4-bit exponent, 8-bit mantissa |
| Ah, Bh | 16 | current position: high, low |
| Ch | 8 | pan, 0 left to 15 right |
| Dh | 8 | ramp control: as voice control, but bit 2 means IRQ at end address without stopping or looping |
| Eh | 8 | active voices minus 1, OR `C0h` (14 to 32 voices) |
| 8Fh | 8 | which voice interrupted: bits 4-0 voice, bit 7 clear = voice end, bit 6 clear = ramp end |

- An address `a` is written as high = `a >> 7` (13 bits), low = `(a AND 7Fh) << 9`.
- The chip changes some control bits itself: write the voice control and ramp control twice, about 5 microseconds apart.
- In the handler read `8Fh` until bits 7 and 6 are both set. Block interrupts while you select a voice and register.
- A 16-bit sample cannot cross a 256 KB boundary, and nor can one DMA transfer. For 16-bit data on a 16-bit DMA
  channel the address is changed: keep bits 18-19, and halve bits 0-17. 16-bit voices need the same (unverified).
- DMA uploads start on a 16-byte boundary (32 on a 16-bit channel).

### Pitch and volume

`frequency register = (sample rate * 1024) / divisor`, rounded, bit 0 clear. The card serves one voice every 1.6
microseconds, so the output rate falls as voices are added:

| Active voices | 14 | 16 | 20 | 24 | 28 | 32 |
|---|---|---|---|---|---|---|
| Divisor (output rate, Hz) | 44100 | 38587 | 30870 | 25725 | 22050 | 19293 |

- Ramp speed byte: bits 5-0 step (1 to 63), bits 7-6 step every 1, 8, 64 or 512 passes. A full ramp takes from 1.4 ms
  (`3Fh`, 14 voices) to about 47 s (`C1h`). The start value must be below the end; set bit 6 of `Dh` to go down.
- Against clicks: ramp up when a voice starts, ramp down before you stop it, and leave a stopped voice at volume 0
  on a memory location that holds 0. A stopped voice still adds its current byte to the output.
- Smooth pan moves: two voices, one left and one right, with opposite ramps.

## Pro Audio Spectrum

Cards from Media Vision, with their own registers and a Sound Blaster compatible part. The newer ones (Plus, 16) have
OPL3; the PAS 16 adds 16 bit. Default base `388h`; others `384h`, `38Ch`, `288h`.

- Ports are written as if the base were `388h`; XOR each one with `real base XOR 388h`.
- Detect the driver `MVSOUND.SYS`: `INT 2Fh`, `AX=BC00h`, `BX=3F3Fh`, `CX=DX=0`. Present if `BX XOR CX XOR DX` is
  `4D56h` ("MV"). `AX=BC04h` returns the DMA channel in `BL` and the IRQ in `CL`. Factory settings: DMA 1, IRQ 7.

| Port (base 388h) | Use |
|---|---|
| 0B88h | mixer |
| 0B89h | interrupt status |
| 0B8Ah | filter; bit 6 runs the sample rate timer, bit 7 the sample count timer |
| 0B8Bh | interrupt mask: bits 0-1 FM, 2 sample rate, 3 sample count, 4 MIDI |
| 0F88h | PCM data |
| 0F8Ah | channel routing; bit 4 play (else record), bit 5 mono, bit 6 PCM on, bit 7 DMA request on |
| 1388h, 1389h | timers: sample rate (`1193180 / rate`), samples per interrupt |
| 138Bh | timer control: set the mode here before loading a timer, and wait about 2 microseconds |
| 178Ah, 178Bh | MIDI data and control (PAS 16 and Plus) |

- The newer chip treats the rate timer as 8 bit. On a 16-bit DMA channel halve the sample count.
- Without auto-init, turn PCM off in the interrupt, set up the next block, then turn it on again.

## MIDI and MPU-401

MIDI is a serial line at 31250 baud, 8 data bits, 1 stop bit. An MPU-401 compatible port is usually at `330h` (data)
and `331h` (status when read, command when written); some cards use `300h`. The discs give only these ports. The rest
of this table is from general knowledge and is unverified:

| Item | Value |
|---|---|
| reset | command `FFh`; wait for the answer `FEh` in the data port |
| UART mode (plain bytes in and out) | command `3Fh`, answer `FEh` |
| before writing data or a command | status bit 6 must be 0 |
| before reading data | status bit 7 must be 0 |

| Message (`n` = channel 0 to 15) | Bytes |
|---|---|
| note off / on | `8n` or `9n`, note (60 = middle C), velocity; on with velocity 0 means off |
| controller | `Bn`, number, value (7 volume, 10 pan, 123 all notes off) |
| program change | `Cn`, instrument |
| pitch bend | `En`, low 7 bits, high 7 bits (middle `2000h`) |

Channel 10 (`n` = 9) is drums in General MIDI. Send "all notes off" on every channel before the program ends.

Other ways to MIDI: the DSP commands above, the UltraSound ports, or the Pro Audio Spectrum ports.

## Sampled sound on the PC speaker

The speaker has only two positions. To play samples, vary how long it is pushed out in each sample period.

1. Write `90h` to port `43h` (channel 2, low byte only, mode 0) and set bits 0 and 1 of port `61h`.
2. Run timer channel 0 at the sample rate.
3. In the handler write a pulse length to port `42h`: `sample * top / 255`, where `top = 1193181 / rate`.
4. At the end clear bits 0 and 1 of port `61h` and restore `B6h` and the timer.

- At 22 kHz there are only about 54 volume steps. Make a 256-entry table in advance.
- The sample rate is heard as a whistle. At 11 kHz, play each sample twice at 22 kHz so that it is less audible.
- The sound is quiet, and may not work on the piezo speakers of some laptops.
- A software-only form without the timer (loops with interrupts off) depends on the processor speed: avoid it.
