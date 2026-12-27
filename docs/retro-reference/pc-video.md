# PC video: CGA, Hercules, EGA, VGA, Mode X, SVGA and VESA

Facts collected from the sources in the [index](README.md), in our own words. Register values were **not** tried on
hardware for this page. "Unverified" marks what the sources did not confirm. Hercules setup code is in
[`platforms/dos/reference`](../../platforms/dos/reference/README.md).

Contents: [detection](#which-card), [text mode](#text-mode), [CGA](#cga), [Hercules](#hercules), [EGA](#ega),
[VGA registers](#vga-registers), [mode 13h](#mode-13h-320-x-200-256-colours), [Mode X](#unchained-vga-and-mode-x),
[palette](#palette-and-fades), [retrace](#the-retrace), [scrolling](#smooth-scrolling),
[sprites](#sprites-and-fast-copies), [raster tricks](#raster-copper-tricks), [SVGA](#svga-chipsets-without-vesa),
[VESA](#vesa-bios-extension-12), [16 and 32 bit](#16-and-32-bit-dos-practicalities).

## Which card

| Test | Result |
|---|---|
| `AX=1A00h`, int 10h | `AL=1Ah`: a VGA-class BIOS; `BL` = active display (7 VGA mono, 8 VGA colour) |
| `AH=12h`, `BL=10h` | `BL` changed: EGA or better; `BL` 0 to 3 = 64, 128, 192, 256 KB; `BH=1`: mono monitor |
| word at `0040:0063` | CRT controller base: `3B4h` = monochrome, `3D4h` = colour |
| port `3BAh` bit 7 | changes while you watch it: Hercules, not a plain MDA (bits 6-4: 000 HGC, 001 Plus, 101 InColor) |

Useful BIOS data (segment `40h`): `49h` mode, `4Ah` columns, `4Ch` page size, `4Eh` page start, `50h` cursor positions
(8 pages), `63h` CRTC port, `84h` rows minus 1, `85h` character height (the last two need EGA or later).

## Text mode

Colour text is at `B800:0000`, monochrome at `B000:0000`. Each cell is two bytes: character, then attribute.

| Attribute bits | Meaning |
|---|---|
| 0-3 | foreground colour (bit 3 = bright) |
| 4-6 | background colour |
| 7 | blink, or bright background if blink is off (`AX=1003h`, `BL=0`) |

Colours 0 to 15: black, blue, green, cyan, red, magenta, brown, light grey, dark grey, light blue, light green, light
cyan, light red, light magenta, yellow, white. On a monochrome card, foreground 1 on background 0 is underlined.

- An 80 x 25 page is 4000 bytes. Ask `0040:004C` for the page spacing; page flipping: `AH=05h`.
- Writing directly to memory is much faster than the BIOS calls.
- Cursor: CRTC registers `0Eh`/`0Fh` hold `row * 80 + column`; bit 5 of register `0Ah` hides it. BIOS: `AH=01h` shape,
  `AH=02h` position. Some BIOSes report the colour cursor shape on a mono screen.
- VGA character cells are 9 x 16 dots (720 x 400); EGA uses 8 x 14. Attribute controller register `10h` bit 2 makes the
  9th column continue the 8th for line drawing characters.
- More rows on VGA/EGA: load the ROM 8 x 8 font with `AX=1112h` (43 or 50 lines). `AX=1130h` returns ROM font pointers
  (`BH=03h` 8 x 8, `02h` 8 x 14, `06h` 8 x 16), handy for drawing text in graphics modes.

Box drawing codes (decimal):

| | top left, T, top right | left T, cross, right T | bottom left, T, right | horizontal, vertical |
|---|---|---|---|---|
| single | 218 194 191 | 195 197 180 | 192 193 217 | 196 179 |
| double | 201 203 187 | 204 206 185 | 200 202 188 | 205 186 |

## CGA

| Mode | Picture |
|---|---|
| 04h / 05h | 320 x 200, 4 colours, 2 bits per pixel (05h: colour burst off) |
| 06h | 640 x 200, 2 colours |

Memory is at `B800h`, 80 bytes per line, in two banks: even lines from offset 0, odd lines from offset `2000h`.

| Port | Bits |
|---|---|
| `3D8h` mode | 0 80-column text; 1 320 graphics; 2 black and white; 3 video on; 4 640 graphics; 5 blink |
| `3D9h` colour | 0-3 background or border colour (640 mode: the foreground); 4 bright; 5 palette |
| `3DAh` status | 0 memory can be touched without disturbing the picture; 3 vertical retrace (about 1.25 ms) |

Palette 0 is green, red, brown; palette 1 is cyan, magenta, white. On original CGA cards, writing text memory outside
the retrace makes "snow" (dots): wait on `3DAh`.

## Hercules

720 x 348, 1 bit per pixel, at `B000h`. Four banks of lines, 90 bytes per line:

`offset = 2000h * (y & 3) + 90 * (y / 4) + x / 8` (the leftmost pixel is bit 7).

There is room for a second page at `B800h`. The BIOS has no Hercules graphics mode, so you program the card:

1. Port `3BFh`: bit 0 = 1 allows graphics mode, bit 1 = 1 also enables the upper 32 KB (second page). Leave bit 1
   clear if a colour card at `B800h` may be present.
2. Port `3B8h` = 0 (video off), write the 6845 registers through `3B4h` (index) and `3B5h` (data).
3. Port `3B8h` = `0Ah` (graphics, video on). To show page 1 set bit 7 as well (unverified).

| 6845 register | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|---|
| graphics | 35h | 2Dh | 2Eh | 07h | 5Bh | 02h | 57h | 57h | (not set) | 03h |
| text (to go back) | 61h | 50h | 52h | 0Fh | 19h | 06h | 19h | 19h | 02h | 0Dh |

For text set `3B8h` = `29h` (80 columns, video on, blink) and clear the screen. Registers `0Ah`/`0Bh` shape the cursor
(the usual text setup writes `0Bh` and `0Ch`).

## EGA

| Mode | Picture | Pages (with 256 KB) |
|---|---|---|
| 0Dh | 320 x 200, 16 colours | 8 |
| 0Eh | 640 x 200, 16 colours | 4 (some lists say 5; unverified) |
| 0Fh | 640 x 350, monochrome | 2 |
| 10h | 640 x 350, 16 colours (4 on a 64 KB card) | 2 |

- Memory is four bit planes at `A000h`; one byte is 8 pixels, and each pixel takes one bit from each plane.
- The registers are mostly **write only**: keep your own copy of what you set. The BIOS cannot save the state.
- The 16 palette registers choose from 64 colours (two bits each of red, green and blue).
- Page 1 in a 640 x 400 16-colour mode starts at offset `7D00h` (32000), set with the CRTC start address.

## VGA registers

| Ports | Block |
|---|---|
| `3C0h`/`3C1h` | attribute controller (index and data share `3C0h`; reading `3DAh` resets it to "index") |
| `3C2h` write, `3CCh` read | miscellaneous output |
| `3C4h`/`3C5h` | sequencer |
| `3C6h` to `3C9h` | DAC (palette) |
| `3CEh`/`3CFh` | graphics controller |
| `3D4h`/`3D5h` | CRT controller (`3B4h`/`3B5h` in monochrome modes) |

A 16-bit `OUT DX,AX` to an index port writes the index (`AL`) and the data (`AH`) at once.

| Register | Holds |
|---|---|
| Misc output | bit 0 colour/mono ports, bits 2-3 dot clock, bits 6-7 sync polarity (400, 350 or 480 lines) |
| Sequencer 01h | bit 3 halve dot clock, bit 5 screen off (faster memory access) |
| Sequencer 02h | planes enabled for writing (bits 0-3) |
| Sequencer 04h | bit 3 chain-4, bit 2 turns odd/even off |
| CRTC 00h-07h | horizontal timing, vertical total; 07h holds the 9th and 10th bits of vertical values |
| CRTC 09h | bits 0-4 scan lines per row minus 1, bit 7 double scan |
| CRTC 0Ch, 0Dh | display start address |
| CRTC 11h | vertical retrace end; bit 7 = 1 write protects registers 00h-07h (clear it first) |
| CRTC 13h | offset: logical line length. In unchained modes a line is 2 x this many bytes (normally 40 = 80 bytes) |
| CRTC 14h, 17h | doubleword and word/byte addressing |
| CRTC 18h | line compare (split screen) |
| Graphics 00h, 01h | set/reset colour and which planes use it |
| Graphics 03h | rotate, and AND/OR/XOR with the latches |
| Graphics 04h | plane to read |
| Graphics 05h | write mode (bits 0-1), bit 6 = 256 colours |
| Graphics 08h | bit mask: 0 bits come from the latches |
| Attribute 10h | bit 3 blink, bit 5 = panning does not move the split part |
| Attribute 13h | horizontal pixel panning |

**Latches and write modes.** Every read from video memory loads one byte of each plane into four latches.

| Write mode | A CPU write does |
|---|---|
| 0 | writes the data (rotate, set/reset, logic and bit mask apply) |
| 1 | writes the latches back: a fast copy inside video memory, 4 bytes per write |
| 2 | data bits 0-3 are a colour, spread over the planes |
| 3 | data is a bit mask for the set/reset colour (VGA only): fast text |

Wrong timing values can damage old fixed-frequency monitors. Test new register sets with care.

## Mode 13h (320 x 200, 256 colours)

`AX=0013h`, interrupt `10h`. One byte per pixel at segment `A000h`, offset `y * 320 + x` (on old CPUs
`(y << 8) + (y << 6) + x`). Simple and fast, but only one page: of the card's 256 KB only every fourth byte can be
reached.

## Unchained VGA and Mode X

The memory is four planes. Turn chaining off and all of it is usable:

1. Set mode 13h.
2. Sequencer (`3C4h`) register 4 = `06h` (chain-4 off).
3. CRT controller (`3D4h`): register `17h` = `E3h` (byte mode), register `14h` = 0 (doubleword off).
4. Clear memory with all four planes enabled (the mode set cleared only a quarter of it).

A line is now 80 bytes and pixel `x` is in plane `x & 3`, at offset `y * 80 + x / 4`. Choose the plane to write with
sequencer register 2 (a bit for each plane), and the plane to read with graphics controller register 4.

- This gives **four pages** at 320 x 200. **Mode X** is the 320 x 240 variant (square pixels, three pages).
- Writing with all four planes enabled fills four pixels at once: fast clears and spans.
- Draw on a hidden page and show it by setting the CRT start address (registers `0Ch`, `0Dh`).
- Port writes are slow: draw all pixels of one plane, then change the plane, not the other way round.

**320 x 240**, after the steps above: `3C2h` = `E3h`, then these CRT registers in order.

| Register | 11h | 06h | 07h | 10h | 11h | 12h | 15h | 16h |
|---|---|---|---|---|---|---|---|---|
| Value | 2Ch (unlock) | 0Dh | 3Eh | EAh | ACh (lock) | DFh | E7h | 06h |

**Line height.** Register `09h` = `40h` shows each memory line once (320 x 400, or 480 lines with the Mode X timing),
`41h` twice (200/240), `43h` four times (100/120).

**Other sizes** reachable on plain VGA with other timing tables (a tool such as TWEAK produces them):

| Widths | Heights seen | Remarks |
|---|---|---|
| 256 | 200, 224, 240, 256 | 256 x 256 can stay chained: offset = `y * 256 + x`, one page, all 64 KB used |
| 320 | 200, 240, 400, 480 | the safest |
| 360 | 200, 240, 282, 360, 400, 480 | very safe on the card; needs other horizontal timing |
| 376 | 282, 308, 564 | some monitors cannot show them |
| 400 | 300, 600 | need an SVGA-capable monitor; fail on many LCDs and basic VGA screens |

Pages = 262144 / (width x height), rounded down.

- On SVGA cards the same unchaining applied to the 640 x 400 x 256 mode (VESA 100h) gives 160 bytes per line, one
  page and no bank switching.
- "FakeMode": 320 x 400 with two pages swapped every frame mixes colours by eye (about 3840 fixed colours). It
  flickers and needs exact timing.

## Palette and fades

Write the first colour number to `3C8h`, then red, green and blue (0 to 63) to `3C9h` for each colour in turn. To read,
write the number to `3C7h`. The number advances by itself. A fade writes the changed values every step, scaled down or
moved towards a target colour (for example red for "hit").

- On a slow machine 768 bytes may not fit into one retrace: send 128 or 64 colours per frame, or use `REP OUTSB`
  (80186 and later).
- Keep the palette in your own memory; do not read it back from the card.
- BIOS (slower): `AX=1010h` one colour, `AX=1012h` a block, `AX=1015h`/`1017h` read, `AX=1001h` border.
- In 16-colour modes a pixel goes through attribute registers 0 to 15 first; their value selects the DAC entry.

## The retrace

Port `3DAh` bit 3 is set during vertical retrace. Wait for it to clear and then to set before changing the palette,
to avoid noise and tearing. The frame rate is 60 to 70 Hz.

- The CRT start address is taken over at the start of the retrace. Write both bytes while the picture is being drawn,
  then wait for the retrace; change pixel panning after the retrace has begun. Writing the two bytes across that moment
  gives one broken frame.
- VGA has no dependable retrace interrupt. Instead, program the timer (PIT) to fire a little before each retrace, wait
  the rest in the handler, and restart the timer there.
- `3DAh` bit 0 is set while nothing is being displayed (horizontal or vertical blanking).

## Smooth scrolling

- Vertical: add one line (80 in unchained modes) to the start address. To scroll without end, keep two pages: draw the
  new row both just below and just above the visible window, and wrap the offset after one page.
- Horizontal: the start address moves four pixels at a time; the pixel panning register gives the single pixels
  between. Read `3DAh`, write `33h` to `3C0h` (register 13h, screen stays on), then the value. In 256-colour modes
  the values are 0, 2, 4, 6 for 0 to 3 pixels.
- To draw a column off screen, make the logical line wider than the screen with CRTC register `13h`.
- Draw only the new row or column; the card moves the rest.
- Parallax: move each layer at its own speed, back to front, with a transparent colour in the front layers. The
  hardware scrolls one layer only, so parallax usually means redrawing.

**A layout for scrolling in all directions** (16 x 16 tiles, 320 x 200 window): three pages of 352 x 240 pixels
(88 bytes x 240 = 21120 bytes each, 63360 in all): visible, drawing, and a clean copy of the background. Move the
window inside the page; when it reaches the edge, shift the pages and draw one new row or column of tiles. Erase
sprites by copying from the clean page. Addresses wrap at 64 KB; some SVGA cards do not wrap the display there.

**Split screen** (status bar). CRTC `18h` is the low byte of a 10-bit line number; bit 8 is bit 4 of `07h`, bit 9 is
bit 6 of `09h`. From that scan line down the card shows memory from address 0, so put the status bar there and the
game pages after it. In double-scanned modes (200, 240 lines) give twice the pixel line. Set attribute `10h` bit 5 so
that panning does not shake the status bar.

## Sprites and fast copies

PC cards have no hardware sprites (the text cursor is the only movable object). The usual methods:

| Method | How it works | Good for |
|---|---|---|
| Buffer in RAM | draw everything in a 64000 byte buffer, copy it in one go | mode 13h; simplest |
| Dirty rectangles | as above, copy only the areas that changed | few small moving things; no page flip |
| Save and restore | keep the background under each sprite, put it back before moving | few sprites |
| Page flipping | draw on a hidden page, change the start address | unchained and EGA modes; no tearing |
| Latch copy | keep sprites or tiles in unused video memory, copy with write mode 1 | 4 pixels per write |
| Compiled sprites | turn each sprite into code that stores only its solid pixels | fastest; uses memory, hard to clip |

- Slow video memory is the limit: write each screen byte once, and read from the card as little as possible.
- Latch copies need source and destination in the same 4-pixel alignment; make shifted copies or draw by plane.
- In unchained modes, a sprite kept in "planar" order (all plane 0 bytes, then plane 1, ...) needs only four plane
  changes.
- Animation: each object holds its frame list and a delay; step the frame when the delay runs out.

## Raster ("copper") tricks

The PC has no copper chip. The CPU polls `3DAh` and changes one DAC colour on each scan line, giving colour bars and
gradients with more than 256 colours on screen.

1. Disable interrupts and wait for the vertical retrace.
2. For each line wait for bit 0 to go from 0 to 1, then write colour number, red, green and blue.
3. Enable interrupts again.

- The DAC takes a colour over when the third byte arrives, so send two bytes early and the third in the blank period.
- Changing colour 0 paints the background and border without touching video memory.
- 200-line modes are double scanned: there are 400 retraces per picture.
- The whole frame is spent waiting, and too-late writes show as dots. Timing varies from machine to machine.
- Simple bars without this: fill each line with its own colour number and rotate the palette once per frame.

## SVGA chipsets without VESA

Cards with more than 64 KB per screen show a 64 KB window at `A000h` and each chip moves it differently. Use VESA when
you can. The table below comes from two old free libraries; the authors had not tested every chip, and writing these
ports on the wrong card can upset the display.

| Chip | Recognise | Unlock, then select the bank | Unit |
|---|---|---|---|
| Tseng ET3000 | port probing | `3CDh` = `40h \| bank << 3 \| bank` (write bits 0-2, read bits 3-5) | 64 KB |
| Tseng ET4000 | CRTC 33h is writable | `3BFh`=3, `3D8h`=`A0h`; `3CDh` = read bank << 4, write bank | 64 KB |
| Trident 8900 | sequencer 0Bh reads 3 or more (below 3: 8800) | read seq 0Bh; seq 0Eh = `bank ^ 2` | 64 KB |
| Paradise / WD | text `VGA=` at `C000:007D` | GC 0Fh=05h; GC 09h = bank | 4 KB |
| Cirrus GD54xx, AcuMOS | port probing | seq 06h=12h; GC 09h = bank | 4 KB |
| ATI 18800/28800 | `761295520` at `C000:0031` | port from the word at `C000:0010`, index B2h bits 1-4 | 64 KB |
| Video7 (version 4) | `AX=6F00h` returns `BX`='V7' | seq 06h=EAh; seq E8h = `bank << 4` | 64 KB |
| Chips & Technologies | `AX=5F00h` returns `AL=5Fh` | `46E8h`=1Eh, `103h`=80h, `46E8h`=0Eh; `3D6h` index 10h | 16 KB |
| Oak OTI-067/077 | port probing | port `3DEh` index 11h = bank in both halves | 64 KB |
| Genoa GVGA | signature `77h xx 66h 99h` | seq 06h = `40h \| write << 3 \| read` | 64 KB |
| NCR 77C22E | port probing | seq 18h = bank, seq 19h = 0 | 16 KB |
| Compaq QVision | `AX=BF03h` | GC 0Fh=05h; GC 45h = bank | 4 KB |

"Seq" is the sequencer (`3C4h`), "GC" the graphics controller (`3CEh`). The signature of the Genoa card is at the ROM
offset given by the byte at `C000:0000`. S3 cards were used through VESA in these libraries.

256-colour mode numbers (`AX` = number, int 10h) differ between boards; these are the common ones:

| Chip | 640x400 | 640x480 | 800x600 | 1024x768 |
|---|---|---|---|---|
| Tseng ET4000 | 2Fh | 2Eh | 30h | 38h |
| Trident 8900 | 5Ch | 5Dh | 5Eh | 62h |
| Paradise / WD | 5Eh | 5Fh | 5Ch | 60h |
| ATI | 61h | 62h | 63h | 64h |
| Chips & Technologies | 78h | 79h | 7Bh | |
| Oak | | 53h | 54h | 59h |
| NCR | 5Eh | 5Fh | 5Ch | 62h |
| Video7 (`AX=6F05h`, mode in `BL`) | 66h | 67h | 69h | |

## VESA BIOS extension 1.2

Calls are `AX=4F00h` to `4F07h` on interrupt `10h`; `AX=004Fh` on return means success (`AL=4Fh` alone only means the
function exists).

| Function | Does |
|---|---|
| 00 | card information and the list of modes (`ES:DI` buffer of 256 bytes) |
| 01 | information about mode `CX` (ask before you set it) |
| 02 / 03 | set mode `BX` (bit 15: do not clear memory) / read the mode |
| 04 | save and restore the video state |
| 05 | move a window over video memory: `BH`=0 set, `BL` window (0 or 1), `DX` position in granularity units |
| 06 / 07 | logical line length / display start |

Card information: signature `VESA`, version (major in the high byte), name string, capability bits, pointer to a mode
list ending with `FFFFh`, memory in 64 KB units. Some listed modes may not work: check each with function 01.

| Mode information offset | Field |
|---|---|
| 0 (word) | attributes: bit 0 supported, bit 2 BIOS text output, bit 3 colour, bit 4 graphics |
| 2, 3 | window A and B: bit 0 exists, bit 1 readable, bit 2 writable |
| 4, 6 (words) | window granularity and size in KB |
| 8, 10 (words) | window A and B segments |
| 12 (far pointer) | bank switch routine, callable directly: much faster than the interrupt |
| 16 (word) | bytes per scan line (may be more than the visible width) |
| 18, 20 (words) | width, height |
| 24, 25 | planes, bits per pixel |
| 27 | memory model: 3 planar, 4 packed, 5 unchained 256, 6 direct colour |
| 31 onwards | direct colour field sizes and positions (5:6:5 has red at bit 11, green at 5, blue at 0) |

- Never assume the granularity is 64 KB: bank number = address / (granularity x 1024).
- A pixel row, or even one pixel in 24-bit modes, can cross a bank border. Split the copy there.
- With separate read and write windows you can copy inside video memory; with one, go through RAM.
- Some old BIOSes write past the 256 byte buffer: give them 512 bytes.

Modes: 100h 640x400, 101h 640x480, 103h 800x600, 105h 1024x768, 107h 1280x1024 (all 256 colours); 102h, 104h, 106h the
last three sizes in 16 colours; 108h to 10Ch text; 10Dh to 11Bh 15, 16 and 24 bit colour from 320x200 up. Version 1.2
has no linear frame buffer; that came with 2.0.

## 16 and 32 bit DOS practicalities

- Real mode sees 64 KB at a time. A 320 x 200 x 256 screen (64000 bytes) just fits one segment.
- Offsets wrap inside a segment. A large clear or copy needs care: `FFFFh` bytes is one short of 64 KB, so use
  `8000h` words.
- Copy with `REP STOSW`/`MOVSW` (or the 32-bit forms on a 386); keep word writes on even addresses. Many early VGA
  cards sit in 8-bit slots.
- A virtual screen in RAM can have any segment: draw to it with the same code and copy it at the retrace.
- **DOS extenders.** Protected mode needs no banks for your own data, but the card still shows 64 KB at `A0000h`.
  Flat extenders usually let you write to linear `0A0000h` (unverified for each extender). DJGPP 1.x shows the first
  megabyte at `D0000000h`, so graphics memory is at `D00A0000h`; DJGPP 2 uses `dosmemput`, `<sys/farptr.h>` or near
  pointers. BIOS and VESA calls that take buffers need them below 1 MB (see [memory interfaces](pc-memory.md)).
- Restore mode 3, the timer and any hooked interrupts before the program ends, also on errors.

## Which processor

Test from the oldest up, or an 8088 will hang on an unknown instruction. An 8088/8086 pushes the new value of `SP` when
you `PUSH SP`; later chips push the old one. From the 80186 on, an unknown instruction raises interrupt 6, so trying one
instruction of each generation and catching the interrupt tells them apart.
