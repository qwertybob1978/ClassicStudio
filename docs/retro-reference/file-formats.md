# Old file formats

Music, sample, picture, animation, program and archive formats of the DOS and Amiga era. PC formats store multi-byte
numbers little endian (low byte first). Amiga formats (MOD, MED, OKT, IFF) are big endian, and so is MIDI. The facts
come from old documents and source code. "Unverified" marks a value that they do not confirm. Check against real files
before relying on a rare field.

The page covers:

- **Modules**: [MOD](#protracker-mod-amiga), [S3M](#screamtracker-3-s3m), [XM](#fasttracker-2-xm),
  [669](#composer-669), [MTM](#multitracker-mtm), [ULT](#ultratracker-ult), [FAR](#farandole-far),
  [OKT](#oktalyzer-okt), [MED](#med-and-octamed-mmd0-mmd1), [STM](#screamtracker-2-stm),
  [effect commands](#module-effect-commands).
- **Note music**: [MIDI](#standard-midi-file-mid), [MUS](#mus), [CMF](#creative-music-file-cmf),
  [ROL and BNK](#adlib-rol-and-bnk).
- **Digital sound**: [VOC](#creative-voice-voc), [WAV](#wav).
- **Pictures**: [PCX](#pcx), [BMP](#windows-bmp), [GIF](#gif), [IFF and ILBM](#iff-and-ilbm), [TGA](#targa-tga).
- **Animation**: [FLI and FLC](#fli-and-flc), [ANIM](#anim-amiga), [ANM](#deluxepaint-anm).
- **Other**: [fonts](#bitmap-fonts), [programs and object files](#programs-and-object-files),
  [compression](#compression-methods), [archives](#archives), [DXF](#dxf).

## Modules: the idea

A module holds **samples**, **patterns** (rows of notes, one column per channel) and an **order list** that says which
pattern plays when. Each cell has a note, an instrument and an effect.

## ProTracker MOD (Amiga)

| Offset | Size | Content |
|---|---|---|
| 0 | 20 | title |
| 20 | 31 x 30 | samples: name 22, length 2 (words), finetune 1 (low nibble, signed), volume 1 |
| | | (0 to 64), loop start 2, loop length 2 (words) |
| 950 | 1 | song length in orders |
| 951 | 1 | restart byte (often 127) |
| 952 | 128 | order list |
| 1080 | 4 | tag: `M.K.` for 4 channels; `6CHN`, `8CHN` and others |
| 1084 | | patterns, then sample data (signed 8 bit) |

A pattern has 64 rows; a cell is 4 bytes: instrument high nibble and period high nibble, period low byte, instrument low
nibble and effect, effect parameter. Very old 15-sample modules have no tag.

- Other tags: `M!K!` (more than 64 patterns), `FLT4` and `FLT8` (StarTrekker).
- Channel order: 1 and 4 play left, 2 and 3 right.
- A loop is used only if its length is more than 1 word. Keep the first word of a sample zero.
- Playback rate is `clock / (2 * period)`; the clock is 7093789.2 Hz (PAL) or 7159090.5 Hz (NTSC).
- Periods for finetune 0, C to B:

| Octave | Periods |
|---|---|
| 1 | 856 808 762 720 678 640 604 570 538 508 480 453 |
| 2 | 428 404 381 360 339 320 302 285 269 254 240 226 |
| 3 | 214 202 190 180 170 160 151 143 135 127 120 113 |

## ScreamTracker 3 (S3M)

Header: song name (28 bytes), then `1Ah`, type 16, counts of orders, instruments and patterns, flags, tracker version,
sample signedness (2 = unsigned), the tag `SCRM` at 2Ch, global volume, initial speed and tempo, master volume (bit 7 =
stereo), and 32 channel settings at 40h (0 to 7 left, 8 to 15 right, 16 and up AdLib, 255 unused).

After the header come the order list (255 ends the song, 254 is skipped) and then 16-bit **parapointers** to each
instrument and pattern: file offset divided by 16.

- A sample header ends in `SCRS`: type 1, DOS file name, data parapointer (24 bits), length, loop start and loop end
  (the end is one past the last byte), volume 0 to 64, flags (1 loop, 2 stereo, 4 16-bit) and the playback rate of
  middle C ("C2SPD").
- An AdLib instrument ends in `SCRI` and holds the eleven register values for the two operators.
- A pattern is a length word and packed data for 64 rows. A zero byte ends a row. Otherwise the low 5 bits are the
  channel; bit 32 says note and instrument follow, bit 64 volume, bit 128 command and value.

ST3 period table for octave 4 (C to B): 1712 1616 1524 1440 1356 1280 1208 1140 1076 1016 960 907. Its periods are four
times the Amiga's, for finer slides. Playback rate is `14317056 / period`, with
`period = 8363 * 16 * (table[note] >> octave) / C2SPD`.

## FastTracker 2 (XM)

- Starts with `Extended Module: ` (17 bytes), module name (20), `1Ah`, tracker name (20), version (usually 0104h).
- Header: size, song length, restart position, channels (up to 32), patterns (up to 256), instruments (up to 128), flags
  (bit 0: linear frequencies instead of Amiga periods), default tempo and BPM, 256 orders.
- Patterns: header length, packing type 0, rows (1 to 256), data size. A cell is note, instrument, volume column,
  effect, parameter. If the first byte has bit 7 set it is a mask: bits 0 to 4 say which of the five follow.
- An instrument has its own samples, a table of 96 bytes mapping notes to samples, volume and panning envelopes of up to
  12 points with sustain and loop points, vibrato and fade out.
- Sample data is stored as **differences**: each value is added to the running total.
- Linear frequencies: `period = 7680 - note * 64 - finetune / 2`, `rate = 8363 * 2 ^ ((4608 - period) / 768)`.

## Composer 669

| Offset | Size | Content |
|---|---|---|
| 0 | 2 | tag: `if` (669) or `JN` (Extended 669) |
| 2 | 108 | song message |
| 110 | 1 | number of samples (0 to 64) |
| 111 | 1 | number of patterns (0 to 128) |
| 112 | 1 | loop order |
| 113 | 128 | order list |
| 241 | 128 | tempo of each pattern |
| 369 | 128 | break row of each pattern |
| 497 | 25 each | samples: file name 13, length 4, loop start 4, loop end 4 |
| | 1536 each | patterns: 64 rows x 8 channels x 3 bytes, then the sample data |

Cell: byte 0 holds the note (high 6 bits, `12 * octave + note`) and the top 2 bits of the instrument. Byte 1 holds the
low 4 bits of the instrument and the volume (low nibble). Byte 2 is command (high nibble) and value. Byte 0 = `FEh`
means volume only, `FFh` means no note and no volume. Byte 2 = `FFh` means no command.

## MultiTracker (MTM)

| Offset | Size | Content |
|---|---|---|
| 0 | 3 | `MTM` |
| 3 | 1 | version (major and minor nibble) |
| 4 | 20 | song name |
| 24 | 2 | number of saved tracks |
| 26 | 1 | last pattern number |
| 27 | 1 | last order (song length - 1) |
| 28 | 2 | length of the comment |
| 30 | 1 | number of samples |
| 31 | 1 | attributes (0) |
| 32 | 1 | rows per track |
| 33 | 1 | channels to play |
| 34 | 32 | pan position of each channel |
| 66 | 37 each | samples: name 22, length 4, loop start 4, loop end 4, finetune 1, volume 1, flags 1 (bit 0: 16 bit) |

Then: 128 order bytes; the tracks (192 bytes each: 64 cells of 3 bytes); for each pattern 32 words that say which track
each channel plays; the comment; the sample data (**unsigned**).

A cell is 6 bits pitch, 6 bits instrument, 4 bits effect and 8 bits parameter. Track 0 is not saved and means "empty".
Effects are those of ProTracker.

## UltraTracker (ULT)

- Starts with `MAS_UTrack_V00` and `1`, `2` or `3` (15 bytes), then the song title (32 bytes).
- Offset 47: a count of 32-byte blocks of song text that follow (version 2 files and later; 0 before).
- Then 1 byte sample count, and 64 bytes per sample: name 32, DOS name 12, loop start 4, loop end 4, size start 4,
  size end 4, volume 1, mode 1, finetune 2.
- Sample length is `size end - size start`. These are addresses in the UltraSound memory; for 16-bit samples they are
  halved. Mode bits: 4 = 16 bit, 8 = loop, 16 = play backwards. Volume is logarithmic in version 1, later linear.
- Then 256 order bytes, channels - 1, patterns - 1 and (version 3) one pan byte per channel (0 to 15).
- An event is 5 bytes: note (0 = none, 1 to 60), sample, two effect numbers (nibbles), parameter of effect 2, parameter
  of effect 1. `FCh`, count, event repeats an event. A repeat does not cross a pattern end.
- Sample data follows the patterns (signed).

## Farandole (FAR)

- `FAR` and `FEh`, song name (40), `0Dh 0Ah 1Ah`, header length (2), version (`10h`), 16 channel on/off bytes.
- Editor state: 9 bytes, then default tempo (1), 16 pan bytes (0 to 15), 4 more editor bytes, song text length (2) and
  the text.
- Then 256 order bytes, pattern count, order length, loop target and 256 words with the size of each pattern. The header
  is 869 bytes plus the text; use the header length to skip fields added later.
- A pattern is a break row (1), an unused tempo byte and rows of 16 cells. Rows = `(size - 2) / 64`.
- A cell is note (`12 * octave + note + 1`, 0 = none), instrument, volume (nibbles swapped), effect and parameter
  (nibbles).
- After the patterns: 8 bytes of bit flags that say which of the 64 samples are stored. Each stored sample: name 32,
  length 4, finetune 1, volume 1, loop start 4, loop end 4, type (bit 0: 16 bit), loop mode (bit 3: looped), signed
  data.

## Oktalyzer (OKT)

Starts with `OKTASONG`, followed by chunks (4-byte name, 4-byte length), big endian.

| Chunk | Content |
|---|---|
| `CMOD` | 4 words, one per Amiga channel: 1 = the channel is split into two mixed channels |
| `SAMP` | 32 bytes per sample: name 20, length 4, repeat start 2, repeat length 2, pad 1, volume 1 (0 to 64), pad 2 |
| `SPEE` | ticks per row |
| `SLEN` | number of patterns |
| `PLEN` | number of used orders |
| `PATT` | 128 order bytes |
| `PBOD` | one per pattern: row count (2), then 4 bytes per channel and row |
| | (note: 0 = none, 1 to 36; instrument; effect; value) |
| `SBOD` | one per sample: signed 8-bit data |

A sample with a repeat has an attack, a repeated part and a release part after it (played once on command). The units
of the repeat fields are unverified. The notes are the three ProTracker octaves. An older memory-dump variant of the
format exists and is not described here.

## MED and OctaMED (MMD0, MMD1)

Big endian. The file is a set of C structures joined by **offsets from the file start**: always follow the pointers,
and check for zero.

| Offset | Size | Header field |
|---|---|---|
| 0 | 4 | `MMD0` or `MMD1` |
| 4 | 4 | module length |
| 8 | 4 | pointer to the song structure |
| 16 | 4 | pointer to the table of block (pattern) pointers |
| 24 | 4 | pointer to the table of instrument pointers (may be 0) |
| 32 | 4 | pointer to the extension structure (may be 0) |
| 51 | 1 | number of extra songs |

- Song structure (788 bytes): 63 sample records of 8 bytes (loop start and length in words, MIDI channel, MIDI preset,
  volume 0 to 64, transpose), block count (2), song length (2), 256 orders, tempo (2), transpose, flags, flags 2,
  second tempo, 16 track volumes, master volume, instrument count.
- MMD0 block: tracks (1), last line number (1), then per line and track 3 bytes: `xynnnnnn iiiicccc dddddddd`
  (n note, i instrument low bits, x and y instrument bits 4 and 5, c command, d value).
- MMD1 block: tracks (2), last line number (2), pointer to block information, then 4 bytes per cell: note (7 bits),
  instrument (6 bits), command, value.
- Instrument: length (4), type (2): -2 hybrid, -1 synthetic, 0 sample, 1 to 6 multi-octave samples; then the data.

## ScreamTracker 2 (STM)

Taken from a module player's loader (MikMod).

| Offset | Size | Content |
|---|---|---|
| 0 | 20 | song name |
| 20 | 8 | tracker tag, `!Scream!` (compare without regard to case) |
| 28 | 4 | `1Ah`, file type (2 = module), version major and minor |
| 32 | 3 | tempo (speed = high nibble), pattern count, global volume |
| 35 | 13 | reserved |
| 48 | 31 x 32 | samples: file name 12, 0, disk, 2 reserved, length 2, loop start 2, loop end 2, volume 1, |
| | | 1 reserved, C2SPD 2, 6 reserved |
| 1040 | 128 | order list (99 ends it; some documents give 64 entries, so check the file) |

Patterns follow: 64 rows of 4 channels, 4 bytes per cell. Byte 0 is the note (octave in the high nibble, semitone in
the low; 251 to 254 are special codes, meaning unverified). Byte 1 is instrument (high 5 bits) and volume bits 0 to 2.
Byte 2 is volume bits 3 to 6 (high nibble) and command (low nibble, 1 = A, as in S3M). Byte 3 is the parameter.
Samples are signed 8 bit and each starts on a 16-byte boundary. A loop end of `FFFFh` means no loop.

## Module effect commands

MOD, MTM, S3M and XM share most ideas. `x` and `y` are the high and low nibble of the parameter. A module has a
**speed** (ticks per row, default 6) and a **tempo** (BPM, default 125). A tick lasts `2.5 / BPM` seconds (50 per
second at 125).

| Effect | MOD, MTM | S3M | XM |
|---|---|---|---|
| Arpeggio (note, +x, +y semitones) | 0xy | Jxy | 0xy |
| Slide pitch up / down | 1xx / 2xx | Fxx / Exx | 1xx / 2xx |
| Slide to the note | 3xx | Gxx | 3xx |
| Vibrato (speed x, depth y) | 4xy | Hxy | 4xy |
| Slide to note + volume slide | 5xy | Lxy | 5xy |
| Vibrato + volume slide | 6xy | Kxy | 6xy |
| Tremolo (volume wave) | 7xy | Rxy | 7xy |
| Set panning | 8xx (not ProTracker) | S8x | 8xx |
| Start the sample at offset `xx * 256` | 9xx | Oxy | 9xx |
| Volume slide (x up, y down) | Axy | Dxy | Axy |
| Jump to order | Bxx | Bxx | Bxx |
| Set volume (0 to 64) | Cxx | volume column | Cxx |
| Break to a row of the next pattern | Dxy | Cxx | Dxy |
| Speed / tempo | Fxx (below 32: speed) | Axx / Txx | Fxx |
| Fine slide up / down, once per row | E1x / E2x | FFx / EFx (extra fine FEx / EEx) | E1x / E2x |
| Vibrato / tremolo wave | E4x / E7x | S3x / S4x | E4x / E7x |
| Set finetune | E5x | S2x | E5x |
| Loop inside a pattern | E6x | SBx | E6x |
| Retrigger every x ticks | E9x | Qxy (x changes volume) | E9x, Rxy |
| Fine volume slide up / down | EAx / EBx | see the note below | EAx / EBx |
| Cut / delay the note after x ticks | ECx / EDx | SCx / SDx | ECx / EDx |
| Hold the pattern for x rows | EEx | SEx | EEx |

- The break row in `Dxy` (S3M `Cxx`) is written in decimal digits: row = `x * 10 + y`.
- S3M stores the letter as a number (1 = A). S3M fine volume slides are forms of `Dxy` with `F` in one
  nibble (unverified). `Ixy` is tremor, `Vxx` global volume.
- MOD only: `E0x` Amiga audio filter, `E3x` glissando, `EFx` invert loop.
- XM only: `G` global volume, `H` global volume slide, `K` key off, `L` envelope position, `P` panning slide, `T`
  tremor, `X1x` and `X2x` extra fine slides. For many XM effects a parameter of 0 repeats the last value.
- XM volume column: `10h` to `50h` volume (value - 16), `60h`/`70h` slide down/up, `80h`/`90h` fine slide down/up,
  `A0h` vibrato speed, `B0h` vibrato, `C0h` panning, `D0h`/`E0h` pan slide left/right.

Other formats:

- **669**: commands 0 to 5 are a to f: a slide up, b slide down (both linear), c slide to the note, d small pitch
  change, e vibrato, f tempo. Extended 669 adds g (pan slide) and h (quick retrigger). Value 0 stops a to e.
- **ULT**: 1, 2 slides; 3 to the note; 4 vibrato; 5 (1 = no loop, 2 = backwards); A volume slide; B pan (0 to 15);
  C volume (0 to 255); D break; E0x vibrato strength; E1x, E2x fine slides; E9x retrigger; EAx, EBx fine volume;
  ECx cut; EDx delay; F speed.
- **OKT** (numbers are decimal): 1 subtracts from the period and 2 adds to it; 10, 11, 12 three arpeggio patterns;
  13, 17 note down or up each tick; 21, 30 note down or up each row; 15 filter; 25 jump; 27 release; 28 speed;
  31 volume (0 to 64 sets it, higher values slide).
- **FAR**: 1, 2 slides; 3 to the note; 4 retrigger; 5 vibrato depth; 6 vibrato; 7, 8 volume up or down; 9 held
  vibrato; A slide to volume; B pan; C note offset; D, E fine tempo down or up; F tempo.
- **MED**: 0 arpeggio; 1, 2 slides; 3 to the note; 4 vibrato; 5 old vibrato; 8 hold and decay; 9 second tempo (01 to
  20h); A, D volume slide; B order jump; C volume; E synth jump (MIDI: pan); F tempo (00 = next block; FF1, FF3 play
  the note twice or three times; FF2 late start; FF8, FF9 filter off or on; FFE stop the song; FFF stop the note).

## Standard MIDI file (MID)

Two chunk types, each a 4-character name and a 4-byte big-endian length.

| Chunk | Content |
|---|---|
| `MThd` | length 6, then 2 bytes each: format, track count, ticks per quarter note. Format: |
| | 0 one track, 1 tracks played together, 2 independent tracks |
| `MTrk` | events, each preceded by a **delta time** in ticks |

A delta time is a variable-length number: 7 bits per byte, high part first, bit 7 set on every byte except the last, at
most 4 bytes. `40h` is `40`, 128 is `81 00`, 16383 is `FF 7F`.

| Status byte (n = channel) | Data | Meaning |
|---|---|---|
| `8n` | note, velocity | note off |
| `9n` | note, velocity | note on (velocity 0 = note off) |
| `An` | note, pressure | key pressure |
| `Bn` | controller, value | control change |
| `Cn` | program | instrument change |
| `Dn` | pressure | channel pressure |
| `En` | low 7 bits, high 7 bits | pitch wheel, centre 2000h |
| `F0`, `F7` | length, bytes | system exclusive data |
| `FF` | type, length, data | meta event (files only) |

- **Running status**: a byte below 80h means "same status byte as before". Meta and system exclusive events end it.
- Meta types: 01 text, 02 copyright, 03 track name, 04 instrument, 05 lyric, 06 marker, 07 cue, `2Fh` end of track
  (required), `51h` tempo (3 bytes, microseconds per quarter note; default 500000), `54h` SMPTE offset, `58h` time
  signature (numerator, power of two of the denominator, clocks per click, 32nd notes per 24 clocks), `59h` key.
- General MIDI: channel 10 (`n` = 9) is percussion and the note picks the drum: 36 bass drum, 38 snare, 42 closed
  hi-hat, 46 open hi-hat, 49 crash cymbal.

## MUS

A compact one-track relative of MIDI (tools for the games Doom and Raptor use it). Header: `MUS` and `1Ah`, then words:
score length, score start, channel count, 0, instrument count, 0, and the instrument list (0 to 127 melodic, 135 to 181
drums). Each event byte is: bit 7 "a delay follows", bits 4 to 6 type (0 release, 1 play, 2 pitch wheel, 4 controller,
6 end), bits 0 to 3 channel (15 is drums). Play: note (bit 7 set: a volume byte follows). Delays use 7-bit groups like
MIDI. One tick is normally 1/128 second.

## Creative Music File (CMF)

AdLib and Sound Blaster FM music: instruments plus one MIDI-like track.

| Offset | Size | Content |
|---|---|---|
| 0 | 4 | `CTMF` |
| 4 | 2 | version (usually 1.1: minor byte first) |
| 6 | 2 | offset of the instrument block |
| 8 | 2 | offset of the music block |
| 10 | 2 | ticks per quarter note |
| 12 | 2 | ticks per second (timer rate) |
| 14, 16, 18 | 2 each | offsets of title, composer, remarks (0 = none) |
| 20 | 16 | channel-in-use flags |
| 36 | 2 | instrument count |
| 38 | 2 | basic tempo |

An instrument is 16 bytes: modulator then carrier for characteristic, level, attack/decay, sustain/release and wave
(10 bytes), feedback/connection, 5 reserved. The same 16 bytes follow the 36-byte header of an `.SBI` file (`SBI`,
`1Ah`, 32-byte name). The music block is MIDI delta times and channel events. Controllers: `66h` marker, `67h` rhythm
mode on (1) or off (0), `68h` and `69h` shift pitch up or down in 1/128 semitones. In rhythm mode the last five channels
(12 to 16, counted from 1) are bass drum, snare, tom, cymbal and hi-hat.

## AdLib ROL and BNK

**ROL** (AdLib Visual Composer song). Version words 0 and 4; 40 unused bytes; ticks per beat, beats per measure, two
editor scales (words); 1 unused byte; mode byte (0 percussive, 1 melodic); 143 filler bytes; basic tempo (32-bit
float). Then tempo events (count; time word and multiplier float each). Then for each of 11 voices:

| Block | Content |
|---|---|
| notes | 15-byte name, total ticks (word), then pairs of note and duration (words) until the |
| | total is reached. Note 0 is a rest; subtract 60 for the sound driver |
| instruments | 15-byte name, count, then: time (2), instrument name (9), filler (1), unused (2) |
| volume | 15-byte name, count, then: time (2), multiplier float 0 to 1 |
| pitch | 15-byte name, count, then: time (2), float 0 to 2 (1 = no change) |

**BNK** (instrument bank): version (2 bytes), `ADLIB-`, records total and used (words), offsets of the name and data
sections (4 bytes each), 8 zero bytes. A name record is data index (2), a used flag (0 = used) and a 9-byte name,
sorted by name. A data record is percussive flag, voice number, 13 bytes for each of the 2 operators and 2 wave form
bytes. Operator bytes: key scale level, multiplier, feedback, attack, sustain level, sustaining, decay, release, output
level, amplitude vibrato, frequency vibrato, envelope scaling, connection (first operator only).

## Creative Voice (VOC)

`Creative Voice File`, `1Ah`, offset of the first block (usually 26), version, check word (`~version + 1234h`). Then
blocks of type (1 byte) and size (3 bytes): 1 sound (time constant, packing, data), 2 more data, 3 silence, 4 marker,
5 text, 6 and 7 repeat, 8 extended (stereo and high rates), 0 end (no size). Time constant for mono:
`256 - 1000000 / rate`. Packing: 0 is 8-bit, 1 4-bit, 2 2.6-bit, 3 2-bit ADPCM.

## WAV

RIFF chunks: `RIFF`, length, `WAVE`, then a `fmt ` chunk (format 1 = PCM, channels, rate, bytes per second, block
alignment, bits) and a `data` chunk. Each chunk is a 4-character name and a 4-byte length; skip the ones you do not
know. 8-bit samples are unsigned; stereo is left, right.

## PCX

A 128-byte header, then run-length coded lines, plane by plane.

| Offset | Size | Content |
|---|---|---|
| 0 | 1 | `0Ah` |
| 1 | 1 | version: 0, 2, 3 or 5 (5 can carry 256 colours) |
| 2 | 1 | encoding: 1 = RLE |
| 3 | 1 | bits per pixel per plane |
| 4 | 8 | window: x min, y min, x max, y max (inclusive) |
| 12 | 4 | resolution |
| 16 | 48 | 16-colour palette (red, green, blue; 0 to 255) |
| 65 | 1 | number of planes |
| 66 | 2 | bytes per line and plane (even) |
| 68 | 2 | palette type: 1 colour or black and white, 2 grey |

- RLE: a byte with its top two bits set is a count (low 6 bits, 1 to 63) for the next byte; any other byte is itself.
  So a single data byte of `C0h` or more is written as `C1h` and the byte.
- A run does not cross the end of a scan line, but it may cross from one plane to the next.
- 256 colours: the file ends with `0Ch` and 768 palette bytes (start 769 bytes before the end). Divide by 4 for VGA.
- CGA files keep the background colour in the high nibble of byte 16 and the palette bits in the top of byte 19.

## Windows BMP

| Part | Content |
|---|---|
| file header (14 bytes) | `BM`, file size (4), 4 reserved bytes, offset of the pixel data (4) |
| info header (40 bytes) | its size (4), width (4), height (4), planes (2), bits per pixel (2: 1, 4, 8, 24), |
| | compression (4), image size (4), x and y pixels per metre (4 each), |
| | colours used (4), important colours (4) |
| colour table | blue, green, red, 0 for each colour (none for 24 bits) |
| pixels | **bottom line first**; each line padded to 4 bytes |

The header offsets and sizes follow the usual Windows structures (unverified against the sources). The older OS/2-style
header is 12 bytes and uses 3-byte palette entries. Colours used = 0 means the maximum. Pixel order for 1 and 4 bits:
leftmost pixel in the highest bits.

RLE (compression 1 for 8 bits, 2 for 4 bits): a pair `count, value` repeats the value (in 4-bit files the two nibbles
alternate). `00 00` ends a line, `00 01` ends the picture, `00 02 dx dy` moves the position. `00 n` with n = 3 or more
copies n literal pixels, padded to an even number of bytes.

## GIF

1. `GIF87a` or `GIF89a`.
2. Screen descriptor: width, height (words), flags, background index, pixel aspect. Flags: bit 7 global palette
   present, bits 0 to 2 palette size: `2 ^ (value + 1)` entries of red, green, blue.
3. Blocks: `2Ch` image (left, top, width, height, flags: bit 7 local palette, bit 6 interlace, bits 0 to 2 size);
   `21h` extension (`F9h` delay, transparency and disposal; `FEh` comment; `01h` text; `FFh` application).
4. `3Bh` ends the file.

- Image data: one byte "minimum code size" n, then sub-blocks (length byte, up to 255 bytes) ending with length 0.
- LZW: code `2^n` clears the table, `2^n + 1` ends the data, new strings start at `2^n + 2`. Codes start at n + 1 bits
  and grow to at most 12. Codes are packed from the low bit of each byte (unverified against the sources).
- Interlaced row order: every 8th from row 0, every 8th from row 4, every 4th from row 2, every 2nd from row 1.

## IFF and ILBM

IFF is the Electronic Arts chunk format (Amiga). Big endian. A chunk is a 4-character name, a 4-byte length and the
data, **padded to an even size** (the pad byte is not counted). `FORM` chunks hold a type name and more chunks. `LIST`,
`CAT ` and `PROP` group several. Skip chunks you do not know; their order can vary. Types: `ILBM` picture, `8SVX`
sound, `ANIM` animation.

| Chunk | Content |
|---|---|
| `BMHD` | width, height, x, y (words), planes (1), masking (0 none, 1 mask plane, 2 transparent |
| | colour, 3 lasso), compression (0 none, 1 ByteRun1), pad, transparent colour (2), |
| | aspect x and y (1 each), page width and height (2 each) |
| `CMAP` | 3 bytes per colour, 0 to 255 |
| `CAMG` | Amiga display mode, 4 bytes (bit `800h` HAM, bit `80h` extra half bright; unverified) |
| `BODY` | the pixel rows |

- `ILBM` rows are **interleaved bitplanes**: line 0 of plane 0, of plane 1, and so on, then line 1. Each plane line is
  padded to a multiple of 16 bits. A mask plane, if present, follows the colour planes of each line.
- DeluxePaint for PC writes `FORM PBM ` instead: one byte per pixel, each line padded to an even length.
- ByteRun1 (PackBits): read a signed byte n. 0 to 127: copy the next n + 1 bytes. -1 to -127: repeat the next byte
  `1 - n` times. -128: do nothing.

## Targa (TGA)

| Offset | Size | Content |
|---|---|---|
| 0 | 1 | length of the ID text |
| 1 | 1 | colour map present |
| 2 | 1 | image type: 2 = uncompressed true colour; unverified: 1 palette, 3 grey, 9, 10, 11 the same run-length coded |
| 3 | 5 | colour map: first index (2), length (2), bits per entry (1) |
| 8 | 4 | x and y origin |
| 12 | 4 | width, height |
| 16 | 1 | bits per pixel |
| 17 | 1 | descriptor: bit 5 set = first line is the top (else bottom) |

Then the ID text, the colour map and the pixels. 24-bit pixels are stored **blue, green, red**. Version 2 files add an
extension area and a footer after the pixels. The descriptor bits 4, 6 and 7 are read differently by different tools.

## FLI and FLC

Autodesk Animator. A 128-byte header, then frames. Each frame stores only the changes from the one before. An extra
last frame leads back to the first.

| Offset | Size | Header field |
|---|---|---|
| 0 | 4 | file size |
| 4 | 2 | `AF11h` (FLI, 320 x 200) or `AF12h` (FLC, other sizes) |
| 6 | 2 | frame count |
| 8 | 4 | width, height |
| 12 | 2 | bits per pixel (8) |
| 16 | 2 or 4 | delay: 1/70 s ticks (FLI), milliseconds (FLC) |

A frame has a 16-byte header: size (4), `F1FAh`, chunk count, 8 zero bytes. A chunk is size (4), type (2) and data. FLC
may start with a settings frame (the sources give its magic as `00A1h`, unverified): skip it.

| Type | Content |
|---|---|
| 4, 11 | palette: packet count; a packet is colours to skip, colours to set (0 = 256), then red, |
| | green, blue. Type 11 uses 0 to 63, type 4 uses 0 to 255 |
| 12 | changes: first changed line, line count (words); per line a packet count; a packet is |
| | skip (1), count (1, signed): positive = copy count bytes, negative = repeat one byte |
| 7 | changes in words: line count; per line a packet count (negative = skip that many lines); |
| | packets as above, but the count is in 2-byte units |
| 13 | whole screen colour 0 |
| 15 | first frame, run length: per line a packet count, then count (signed): **positive = repeat**, negative = copy |
| 16 | uncompressed screen |
| 18 | small preview picture: ignore |

Note that the sign of the count is opposite in types 12 and 15.

## ANIM (Amiga)

`FORM ANIM` holding one `FORM ILBM` per frame. The first is a normal picture. Later ones hold `ANHD` (operation, mask,
width, height, position, times in 1/60 s, frames back, option bits) and `DLTA` (the changes).

- Operations: 0 full picture, 1 XOR, 2 long-word delta, 3 word delta, 4 general delta, 5 byte vertical delta (the
  common one), 7 short or long vertical delta.
- A delta normally changes the frame **two** back (double buffering); frame 2 changes frame 1.
- Operation 5: `DLTA` starts with 16 pointers (4 bytes each), the first 8 for the bitplanes. Each column of a plane
  is an op count and ops: a byte 1 to 127 skips that many rows; a byte with bit 7 set copies `byte & 127` bytes; 0,
  count,
  value repeats a value. Rows step by the bytes per line.

## DeluxePaint ANM

Starts with `LPF `. A 128-byte header (page count, record count, `ANIM`, width, height, frames per second), 128 bytes of
colour cycling, a palette of 256 x 4 bytes, and a table of 256 page descriptors of 6 bytes (first record, record count,
bytes). The whole header is 2816 bytes. The frames are records inside pages of 64 KB. The pages are not stored in frame
order, so search the table.

## Bitmap fonts

- A raw VGA-style font is one byte per pixel row, leftmost pixel in bit 7, `height` bytes per character, 256
  characters: 8 x 8 is 2048 bytes, 8 x 16 is 4096 bytes. No header, so the height comes from the file size (unverified
  for editors that pad every character to 16 bytes).
- VGA ROM fonts are 8 x 8, 8 x 14 and 8 x 16. BIOS `INT 10h` `AX=1112h`, `1111h`, `1114h` loads them; with 400 scan
  lines that gives 50, 28 or 25 text lines. With `AX=1200h + n`, `BL=30h` choose 200, 350 or 400 lines (n = 0, 1, 2),
  then set the mode again.
- PC Paintbrush font: byte `A0h + width`, byte height, 256 width bytes (each width + 1), then the glyph rows in ASCII
  order, all glyphs the same size.

## Programs and object files

**DOS `.COM`**: no header. Loaded at offset 100h of one segment, after the program segment prefix (PSP).

**DOS `.EXE` (MZ)**, all words:

| Offset | Content |
|---|---|
| 0 | `MZ` |
| 2 | bytes used in the last page |
| 4 | number of 512-byte pages (the last counted even if not full) |
| 6 | number of relocation entries |
| 8 | header size in paragraphs (16 bytes) |
| 10, 12 | minimum and maximum extra paragraphs |
| 14, 16 | initial SS and SP |
| 18 | checksum (0 is accepted) |
| 20, 22 | initial IP and CS |
| 24 | offset of the relocation table |
| 26 | overlay number (0 = main program) |

A relocation entry is offset, segment. The loader adds the load segment to the word found there. SS and CS are relative
to the load segment. Later formats (Windows, OS/2, DOS extenders) keep the MZ stub and put the offset of their own
header at 3Ch.

**Object files (`.OBJ`, Intel OMF)**: a row of records, each type (1), length (2, counts the checksum), data, checksum.

| Type | Record |
|---|---|
| `80h` | THEADR, module name |
| `88h` | COMENT |
| `8Ah` | MODEND, end of module |
| `8Ch` | EXTDEF, external names |
| `90h` | PUBDEF, public names |
| `96h` | LNAMES, list of names |
| `98h` | SEGDEF, segment |
| `9Ah` | GRPDEF, group |
| `9Ch` | FIXUPP, places to patch |
| `A0h`, `A2h` | LEDATA, LIDATA (plain and repeated data) |
| `B0h` | COMDEF, common data |

Many types also have an odd-numbered form (`91h`, `99h`...) with 32-bit fields. A fixup says where (low byte, high
byte, offset, segment or far pointer), whether it is self-relative or segment-relative, and the target (segment, group,
external name or fixed frame).

**Libraries (`.LIB`)**: a header record `F0h` whose full size is the page size (a power of two, 16 to 32768), with the
dictionary offset (4), dictionary size in 512-byte blocks (2) and flags (1 = case sensitive). Each module starts on a
page boundary. The linker takes only the modules it needs; it takes every `.OBJ` given to it.

## Compression methods

| Method | Idea | Seen in |
|---|---|---|
| RLE | count and value for repeated bytes | PCX, BMP, ILBM, FLI, TGA |
| Delta | store only the difference from the value or frame before | XM samples, FLI, ANIM |
| LZSS (LZ77) | copy a string from a window of recent output | ARJ, LZH, many games |
| LZW (LZ78 family) | build a table of seen strings and send table codes | GIF, early ARC |
| Huffman | short bit codes for frequent bytes | second stage in many packers |
| Adaptive Huffman, arithmetic | the statistics change while coding; no table in the file | LZHUF, LZARI |
| ADPCM | store a coarse difference per audio sample | VOC |

- **LZSS as in Okumura's program** (easy on 8-bit machines): a 4096-byte ring buffer filled with spaces, writing
  starts at position 4078. A flag byte describes the next 8 items, lowest bit first: 1 = one literal byte; 0 = two
  bytes: position low 8 bits, then position high 4 bits (high nibble) and length - 3 (low nibble). Lengths are 3 to 18.
- **LZHUF**: the same window with matches up to 60 bytes, adaptive Huffman codes for literals and lengths and a fixed
  code for the upper position bits. Start the file with the unpacked size.
- **LZW** (compress style): codes start at 9 bits and grow to 12; a clear code empties a full table. The decoder must
  handle a code that it has not stored yet: it is the previous string plus its own first byte.
- **Huffman file** (D-Flat help compiler): unpacked size, node count, root, the pairs of child nodes, then the bits.
- DOS-era advice: pick by decoder cost. RLE needs no memory, LZSS needs only the window, LZW and Huffman need tables.

## Archives

- **ARJ**: every header starts with `60h EAh`, a header size (2; 0 = end of archive; at most 2600) and ends with a
  CRC-32. Check the CRC to be sure that the two id bytes are really a header. The main header is followed by one local
  header and the data for each file.
- **LZH / LHA**: each file has a header with a method name: `-lh0-` stored, `-lh1-` adaptive Huffman, `-lh5-` the
  usual later method; also `-lh2-` to `-lh4-`, `-lzs-`, `-lz4-`, `-lz5-` (older variants). Field offsets are not given
  here.
- **ZIP**: the sources have no specification (`ZIPISPEC` there is about a music interface). Use the current PKWARE note.

## DXF

AutoCAD's text exchange format; a simple way to get 3D models into a game. The file is **pairs of lines**: a group code,
then its value. Codes 0 to 9 are text, 10 to 59 decimal numbers, 60 to 79 integers, 999 a comment.

- Sections: `0` / `SECTION`, `2` / name (`HEADER`, `TABLES`, `BLOCKS`, `ENTITIES`), content, `0` / `ENDSEC`. The file
  ends with `0` / `EOF`. A minimal file needs only `ENTITIES` (unverified for every program).
- Group 8 is the layer, 62 the colour index. Points use 10, 20, 30 (x, y, z), a second point 11, 21, 31, and so on.

| Entity | Groups |
|---|---|
| `LINE` | 10/20/30 start, 11/21/31 end |
| `CIRCLE`, `ARC` | centre, 40 radius; arc also 50 and 51 start and end angle (degrees) |
| `3DFACE` | four corners (10 to 13, 20 to 23, 30 to 33); a triangle repeats the third; 70 hides edges |
| `POLYLINE` | flags in 70, then `VERTEX` entities, closed by `SEQEND` |
