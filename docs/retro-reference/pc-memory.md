# PC memory, program loading and disks

Facts for MS-DOS programs. Numbers ending in `h` are hexadecimal; `seg:off` is a real mode address. Values marked
"unverified" could not be confirmed in the sources.

Contents: [addresses](#real-mode-addresses-and-the-memory-map), [memory models](#memory-models),
[loading](#program-loading), [DOS memory](#dos-memory-blocks), [overlays](#overlays-and-running-another-program),
[TSRs](#tsrs-and-dos-re-entrancy), [EMS](#ems-lim-40-interrupt-67h), [XMS](#xms-upper-memory-and-the-hma),
[A20](#the-a20-line), [protected mode](#entering-protected-mode), [DOS extenders](#dos-extenders), [DPMI](#dpmi),
[VCPI](#vcpi), [VDS](#vds-virtual-dma), [disks](#disks-the-bios-level), [file system](#dos-file-system-fat),
[floppies](#floppy-formats), [IDE](#ide-hard-disks), [CD-ROM](#cd-rom-mscdex).

## Real mode addresses and the memory map

A real mode address is `segment * 16 + offset`, so many pairs name the same byte. One segment reaches 64 KB, and the
whole space is 1 MB. A **paragraph** is 16 bytes; DOS counts memory in paragraphs.

| Linear address | Contents |
|---|---|
| 00000-003FF | interrupt vector table: 256 entries of 4 bytes (offset, then segment) |
| 00400-004FF | BIOS data area (segment 40h) |
| 00500 upward | DOS, drivers, TSRs, then programs ("conventional memory") |
| A0000-AFFFF | EGA/VGA graphics memory |
| B0000-B7FFF | monochrome text (Hercules graphics pages also start at B0000) |
| B8000-BFFFF | colour text and CGA graphics |
| C0000-EFFFF | adapter ROMs (video BIOS usually C0000, XT disk controller C8000), EMS frame, upper memory |
| F0000-FFFFF | system BIOS; the processor starts at FFFF0 |
| 100000-10FFEF | high memory area (HMA), the first 64 KB less 16 bytes above 1 MB |
| 100000 upward | extended memory (80286 and later) |

Some BIOSes and disk controllers take the last 1 KB below A0000, so do not assume a full 640 KB.

Useful BIOS data area fields (offsets in segment 40h):

| Offset | Size | Contents |
|---|---|---|
| 00h | 4 words | serial port base addresses (0 = none) |
| 08h | 3 words | parallel port base addresses |
| 10h | word | installed equipment |
| 13h | word | conventional memory in KB |
| 17h | byte | shift key state |
| 1Ah, 1Ch | words | keyboard buffer head and tail |
| 49h | byte | current video mode |
| 6Ch | dword | timer ticks since midnight (about 18.2 a second) |
| 75h | byte | number of hard disks |
| 7Bh | byte | bit 5 set: virtual DMA services are present |

The BIOS reports extended memory with interrupt 15h `AH=88h` (KB above 1 MB) and can copy to and from it with
`AH=87h` (at most 8000h words a call). Use XMS instead when a driver is present, so that programs do not overwrite
each other.

## Memory models

C compilers and assemblers offer these combinations of near (16-bit offset) and far (segment and offset) pointers:

| Model | Code | Data | Pointers (code / data) |
|---|---|---|---|
| tiny | code and data together in 64 KB (can become a `.COM`) | | near / near |
| small | 64 KB | 64 KB | near / near |
| medium | up to 1 MB | 64 KB | far / near |
| compact | 64 KB | up to 1 MB | near / far |
| large | up to 1 MB | up to 1 MB | far / far; one object at most 64 KB |
| huge | up to 1 MB | up to 1 MB | far / far; arrays may pass 64 KB (slower, pointers are normalised) |

`near`, `far` and `huge` can also be set on single pointers. A library must be built for the same model as the program.

## Program loading

| | `.COM` | `.EXE` |
|---|---|---|
| File | a memory image, no header | header starting `MZ`, relocation table, image |
| Size | one segment, under 64 KB with the PSP | limited by free memory |
| Start | CS=DS=ES=SS = PSP segment, IP=100h | CS:IP and SS:SP from the header; DS=ES = PSP segment |
| Memory given | all the largest free block | image plus what the header's minimum and maximum ask for |

DOS recognises an EXE by the `MZ` signature, not by the file name. A `.COM` gets SP at the top of its segment with a
zero word on the stack. In both, `AL` and `AH` are FFh if the first or second argument names a bad drive.

### EXE header

All fields are words. A paragraph count of the header gives where the image starts.

| Offset | Field | Offset | Field |
|---|---|---|---|
| 00h | `MZ` | 0Eh | initial SS, relative to the load segment |
| 02h | bytes used in the last 512-byte page | 10h | initial SP |
| 04h | file length in 512-byte pages | 12h | checksum |
| 06h | number of relocation entries | 14h | initial IP |
| 08h | header size in paragraphs | 16h | initial CS, relative |
| 0Ah | minimum extra paragraphs | 18h | file offset of the relocation table |
| 0Ch | maximum extra paragraphs | 1Ah | overlay number (0 = main program) |

Each relocation entry is an offset word and a segment word. It points to a word in the image; the loader adds the load
segment to that word.

### Program segment prefix (PSP)

DOS builds these 256 bytes in front of every program.

| Offset | Contents |
|---|---|
| 00h | `INT 20h` instruction (old way to exit) |
| 02h | segment just past the memory given to the program |
| 0Ah, 0Eh, 12h | saved vectors 22h (return address), 23h (Ctrl-C), 24h (critical error) |
| 16h | parent's PSP segment (undocumented) |
| 18h | 20-byte table of open file handles |
| 2Ch | segment of the environment |
| 32h, 34h | size and address of the handle table (DOS 3+, undocumented) |
| 5Ch, 6Ch | two file control blocks filled from the first two arguments |
| 80h | length of the command tail |
| 81h-FFh | command tail, ended by 0Dh; 80h is also the default disk transfer area |

Read the command tail before the first FCB-style file search, which uses the same buffer. Redirection (`<`, `>`, `|`)
does not appear in the tail.

The **environment** is a list of `NAME=value` strings, each ended by a zero byte, with one more zero byte at the end.
From DOS 3 a word (normally 1) and the full path of the program follow. It is a copy: changes do not reach the parent.

Exit with `AX=4Cxxh` on interrupt `21h` (`xx` = exit code). DOS then closes the files, frees the program's memory and
restores the three saved vectors. Vectors that you changed yourself (timer, keyboard) are **not** restored.

## DOS memory blocks

Every block has a 16-byte header in the paragraph before it (memory control block): a letter (`M`, or `Z` for the last
block), the owner's PSP segment (0 = free) and the size in paragraphs. DOS walks this chain, so writing past a block
breaks it and DOS stops with a memory allocation error.

| `AH` on int 21h | Action |
|---|---|
| 48h | allocate `BX` paragraphs; ask for FFFFh to learn the largest free block |
| 49h | free the block in `ES` |
| 4Ah | resize the block in `ES` to `BX` paragraphs |
| 58h | get or set the strategy: 0 first fit, 1 best fit, 2 last fit; 40h-42h upper only, 80h-82h upper first |

A `.COM` program that wants to allocate memory or run another program must first move its stack below the new end and
shrink its own block with 4Ah. Subfunctions 5802h and 5803h read and set whether upper memory is part of the chain
(DOS 5). Restore the strategy and the link state before you exit.

## Overlays and running another program

`AH=4Bh` on interrupt `21h` (EXEC), with `DS:DX` the file name and `ES:BX` a parameter block:

| `AL` | Action | Parameter block (words and far pointers) |
|---|---|---|
| 00h | load and run a child with its own PSP | environment segment, command tail, FCB 1, FCB 2 |
| 01h | load but do not run (undocumented, used by debuggers) | as 00h, plus returned SS:SP and CS:IP |
| 03h | load an overlay: no PSP, not started | load segment, relocation factor |

- For 00h, free memory first. For 03h, the memory must already be yours: DOS does not check.
- DOS 2.x destroys all registers including SS:SP across EXEC; save them in the code segment.
- `AH=4Dh` returns the child's exit code once, with how it ended (normal, Ctrl-C, critical error, stayed resident).
- To run a DOS command, run the program named by `COMSPEC` with the tail `/C command`.
- Linkers and compilers have overlay managers (Microsoft LINK uses interrupt `3Fh`; Borland's is called VROOMM). Each
  overlay is loaded over the last one, so no far pointer into it may be kept.
- To give a child nearly all memory, "swapping spawn" libraries copy the parent to EMS, XMS or disk and leave a stub
  of 1-2 KB plus the environment. While swapped out, the parent's interrupt handlers must be unhooked.

## TSRs and DOS re-entrancy

**Staying resident:** `AX=31xxh` with `DX` = paragraphs to keep (counted from the PSP). The old interrupt `27h` is
limited to 64 KB and returns no exit code. Free the environment block (PSP:2Ch) first to save memory.

A well-behaved TSR:

1. Checks whether it is already loaded. Common way: interrupt `2Fh` with its own number in `AH` (C0h-FFh are free for
   programs), or the newer alternate multiplex interrupt `2Dh` (AMIS), which also defines uninstalling.
2. Saves each old vector (`AH=35h`), sets its own (`AH=25h`) and passes calls on to the old one.
3. Unloads only if every vector it hooked still points to it.

**DOS is not re-entrant.** It switches to one of its own internal stacks on each call, so a second call made from an
interrupt destroys the first. Before calling DOS from a handler:

- Get the address of the **InDOS flag** once at start (`AH=34h`); call DOS only when it is 0. The critical error flag
  must also be 0 (in DOS 3 and later it is the byte just before InDOS, unverified; `AX=5D06h` also gives it).
- Hook interrupt `28h`. DOS calls it while it waits for the keyboard; then functions above 0Ch are safe.
- Usual design: the hotkey or timer handler only sets a request; the work runs later from `08h`/`1Ch` or `28h` when the
  flags allow it.
- Also avoid breaking into disk BIOS calls (hook `13h` and keep a busy flag).
- Switch to your own stack, and save and restore the current PSP (`AH=50h`/`51h`), the disk transfer area (`AH=2Fh`
  and `1Ah`), the extended error state and the vectors `23h` and `24h`. If you use EMS, save the page map (47h/48h).

The C library's `malloc`, `printf` and file functions are not re-entrant either.

**Critical errors** (drive not ready, write protect) call interrupt `24h`, which by default asks "Abort, Retry,
Ignore?" on screen. Games should install their own handler and return "fail" (`AL=3`, DOS 3.1+), after which the DOS
call returns an error. Inside the handler do not call DOS file functions.

## EMS (LIM 4.0), interrupt 67h

Detect by the device name `EMMXXXX0` at the interrupt's segment, offset 0Ah. A 64 KB **page frame** holds four windows
of 16 KB.

| `AH` | Call | `AH` | Call |
|---|---|---|---|
| 40h | status | 4Bh-4Dh | handle count, pages of one handle, of all |
| 41h | page frame segment (`BX`) | 4Eh, 4Fh | get or set the whole or a partial page map |
| 42h | free pages (`BX`) and total (`DX`) | 50h | map several pages at once (4.0) |
| 43h | allocate `BX` pages, handle in `DX` | 51h | resize a handle (4.0) |
| 44h | map logical page `BX` into window `AL` | 53h, 54h | handle names and directory (4.0) |
| 45h | free handle `DX` | 55h, 56h | change map and jump, or call (4.0) |
| 46h | version, as BCD in `AL` | 57h | move or exchange a memory region (4.0) |
| 47h, 48h | save and restore the map (interrupt handlers) | 58h, 59h | mappable addresses, hardware data (4.0) |

`AH=0` on return means success. Common errors: 80h/81h driver or hardware failure, 83h bad handle, 85h no handles
left, 87h more pages than exist, 88h not enough free pages, 89h zero pages asked, 8Ah bad logical page, 8Bh bad window.
Handle 0 belongs to the system.

Always free your handle: the pages stay allocated after the program ends.

## XMS, upper memory and the HMA

`AX=4300h` on interrupt `2Fh` returns `AL=80h` when a driver is present; `AX=4310h` returns (in `ES:BX`) the address
you then far-call with the function in `AH`. Allow 256 bytes of stack. `AX=1` means success, `AX=0` failure with a code
in `BL`.

| `AH` | Function | `AH` | Function |
|---|---|---|---|
| 00h | version (BCD); `DX=1` if an HMA exists | 09h | allocate `DX` KB, handle in `DX` |
| 01h, 02h | request and release the HMA | 0Ah | free a block |
| 03h, 04h | A20 on and off (global, for the HMA owner) | 0Bh | move data |
| 05h, 06h | A20 on and off (local, counted) | 0Ch, 0Dh | lock (32-bit address in `DX:BX`) and unlock |
| 07h | is A20 on | 0Eh, 0Fh | block information, resize |
| 08h | largest free block (`AX`) and total (`DX`), KB | 10h, 11h | get and release an upper memory block |

XMS 3.0 adds 32-bit forms for more than 64 MB: 88h query, 89h allocate, 8Eh information, 8Fh resize.

The **move** call takes `DS:SI` pointing to: length (dword, must be even), source handle (word), source offset (dword),
destination handle, destination offset. Handle 0 means the offset is a real mode `seg:off`. Overlapping blocks are only
safe when the source is lower. Handles are scarce, so allocate one large block, and free it before you exit.

Errors: 80h not implemented, A0h no memory left, A1h no handles left, A2h bad handle, ABh block is locked.

**HMA:** the only memory above 1 MB where real mode code can run, at FFFF:0010 to FFFF:FFFF. It has one owner at a
time (often DOS itself, with `DOS=HIGH`). **UMBs** are free RAM between 640 KB and 1 MB, provided by a memory manager.

## The A20 line

An 8086 wraps addresses above FFFFFh to 0. PCs keep that behaviour until address line 20 is enabled. Protected mode
and the HMA need it on.

- Prefer the XMS calls above; they know the machine. DPMI programs already run with A20 on.
- PS/2 and many later machines: set bit 1 of port `92h`. Never set bit 0, which resets the processor.
- AT: wait until bit 1 of port `64h` is clear, write `D1h` to `64h`, wait again, write `DFh` to port `60h`
  (`DDh` turns it off).
- Test instead of trusting: change the byte at FFFF:0010 and see whether 0000:0000 changes too; restore both.
- DOS 5 with `DOS=HIGH` may turn A20 off again when it starts a program.

## Entering protected mode

Only on a plain 80286 or later in real mode. Under a memory manager the processor is already in V86 mode: use DPMI
or VCPI.

1. Turn interrupts off and enable A20.
2. Build a **GDT**: a null entry, then code and data descriptors of 8 bytes. Load it with `LGDT` (it wants the linear
   address of the table).
3. Set bit 0 of `CR0` (286: `LMSW`).
4. Do a far jump at once, to load CS with a selector; then load DS, ES and SS.
5. Before turning interrupts on, load an IDT and move the hardware interrupts away from vectors 08h-0Fh, which are
   processor exceptions in protected mode.

A flat 4 GB data descriptor is the bytes `FF FF 00 00 00 92 CF 00` (code: access byte 9Ah instead of 92h). Loading
such a segment in protected mode and then returning to real mode keeps the 4 GB limit in the hidden part of the
register ("flat real" or "unreal" mode, 386+). It is undocumented, does not work under V86 managers, and is lost when
something else switches modes.

The BIOS can also do the switch for 286-style programs: interrupt 15h `AH=89h`. A 286 has no clean way back to real
mode (it must be reset).

## DOS extenders

An extender switches to protected mode, lets a 32-bit flat program run, and passes DOS and BIOS calls down to real
mode. Most offer the DPMI interface, use an existing DPMI host if there is one, and otherwise run on VCPI, XMS or the
bare machine.

| Extender | Notes |
|---|---|
| DOS/4GW, DOS/32A | the usual choices with Watcom C (from general knowledge, not from the sources) |
| go32 | used by the DJGPP compiler |
| PMODE (Tran) | small DPMI-like kernel in assembly; own terms: free with credit, not to be sold as an extender |
| DOS32 (Adam Seychell), 386Power | assembly programmers' extenders of the same period; check each licence |

The program still needs memory below 1 MB for anything that DOS, the BIOS or the DMA controller must see.

## DPMI

Services for protected mode programs under an extender or Windows. To switch from real mode, call `AX=1687h` on
interrupt `2Fh`: `AX=0` means present, `BX` bit 0 = 32-bit supported, `CL` = processor, `SI` = paragraphs of host data
that you must allocate, `ES:DI` = entry address. Far-call it with the data segment in `ES` and `AX` bit 0 set for a
32-bit program. You return in protected mode with selectors for your old CS, DS, SS (64 KB limit) and the PSP (in ES).
Exit only with `AH=4Ch`.

Calls use interrupt `31h`; carry set means failure. 32-bit values are passed in register pairs.

| `AX` | Function |
|---|---|
| 0000h | allocate `CX` descriptors |
| 0006h, 0007h, 0008h | get base, set base, set limit of a selector |
| 0100h, 0101h | allocate and free DOS memory (returns a real segment and a selector) |
| 0204h, 0205h | get and set a protected mode interrupt vector |
| 0300h | run a real mode interrupt, registers passed in a structure |
| 0303h, 0304h | allocate and free a real mode callback into your code |
| 0400h | version |
| 0501h, 0502h, 0503h | allocate, free, resize a block of extended memory |
| 0600h, 0601h | lock and unlock memory (needed for code and data used by interrupt handlers) |
| 0800h | map a physical address, such as a linear frame buffer, to a linear one |
| 0900h, 0901h | disable and enable virtual interrupts |

## VCPI

The older way for extenders to live with an EMS manager that already holds the processor in V86 mode. Calls are
`AX=DE00h` to `DE0Ch` on interrupt `67h`: presence, get the protected mode interface, allocate and free 4 KB pages,
read the control registers, move the interrupt controller vectors, and switch modes (DE0Ch). The first megabyte must
be mapped the same way on both sides. Use an extender instead of doing this yourself.

## VDS (virtual DMA)

Under a memory manager the address a program sees is not the physical one, and DMA needs the physical one. Check bit 5
of 0040:007B, then use interrupt `4Bh`: `AX=8103h` locks a region and returns its physical address, `8104h` unlocks
it; other `81xxh` calls give a buffer and copy through it. Check for it before a Sound Blaster transfer under EMM386
or Windows.

A DMA transfer must not cross a 64 KB physical boundary (128 KB for 16-bit channels): allocate twice the buffer and
use the half that does not cross.

## Disks: the BIOS level

A sector is addressed by cylinder, head and sector (CHS); sectors count from **1**, the others from 0. Interrupt `13h`:

| `AH` | Function |
|---|---|
| 00h | reset |
| 01h | status of the last operation |
| 02h, 03h, 04h | read, write, verify `AL` sectors at `ES:BX` |
| 05h | format a track |
| 08h | drive parameters |

`CH` = cylinder bits 0-7, `CL` = sector (bits 0-5) and cylinder bits 8-9 (bits 6-7), `DH` = head, `DL` = drive (00h
first floppy, 80h first hard disk). Error codes include 03h write protected, 04h sector not found, 06h disk changed,
09h crossed a 64 KB DMA boundary, 80h not ready. A floppy may only be spinning up: reset and try three times.

The vector of interrupt `1Eh` points to the floppy parameter table (step and load times, motor delay, sector size,
sectors per track, gap lengths, format filler byte). The floppy controller uses ports 3F2h (motor and drive select),
3F4h (status), 3F5h (data) and 3F7h (data rate, disk changed).

Interrupts `25h`/`26h` read and write by logical sector (`AL` drive, `CX` count, `DX` first, `DS:BX` buffer). They
leave the old flags on the stack, which you must pop. Partitions over 32 MB need the extended form.

**Boot:** the BIOS loads one sector to 0000:7C00 and jumps to it. On a hard disk this is the master boot record, which
loads the first sector of the active partition. Both end with the bytes `55h AAh` at offset 1FEh.

**Partition table:** four 16-byte entries at offset 1BEh of the master boot record:

| Offset | Size | Contents |
|---|---|---|
| 0 | 1 | 80h = active, else 0 |
| 1 | 3 | first sector as head, sector plus cylinder high bits, cylinder low |
| 4 | 1 | type: 01h FAT12, 04h FAT16 under 32 MB, 05h extended, 06h FAT16 over 32 MB, 07h HPFS |
| 5 | 3 | last sector, same layout |
| 8 | 4 | first sector counted from the start of the disk |
| 12 | 4 | number of sectors |

## DOS file system (FAT)

A volume holds, in order: reserved sectors (the boot sector first), the FATs (usually two copies), the root directory
(fixed size), then the data area in **clusters** numbered from 2. Sectors are 512 bytes.

**Boot sector fields** (the BIOS parameter block starts at 0Bh):

| Offset | Size | Contents | Offset | Size | Contents |
|---|---|---|---|---|---|
| 00h | 3 | jump to the boot code | 16h | 2 | sectors per FAT |
| 03h | 8 | maker's name | 18h | 2 | sectors per track |
| 0Bh | 2 | bytes per sector | 1Ah | 2 | heads |
| 0Dh | 1 | sectors per cluster | 1Ch | 4 | hidden sectors before the volume |
| 0Eh | 2 | reserved sectors | 20h | 4 | total sectors if 13h is 0 |
| 10h | 1 | number of FATs | 26h | 1 | 29h: the next three fields exist (DOS 4) |
| 11h | 2 | root directory entries | 27h | 4 | serial number |
| 13h | 2 | total sectors | 2Bh | 11 | volume label |
| 15h | 1 | media byte | 36h | 8 | `FAT12` or `FAT16` text |

DOS 1.x disks have no parameter block; then the first FAT byte (the media byte) gives the format.

**FAT entries** are 12 bits (floppies, small partitions) or 16 bits. The count of clusters decides which: under 4085
clusters means FAT12. To read entry `n` of a FAT12, take the word at byte `n + n/2`; keep the low 12 bits if `n` is
even, the high 12 if odd.

| FAT12 | FAT16 | Meaning |
|---|---|---|
| 000 | 0000 | free |
| 002-FEF | 0002-FFEF | next cluster of the file |
| FF7 | FFF7 | bad cluster |
| FF8-FFF | FFF8-FFFF | last cluster of the file |

First sector of cluster `c` = data area start + `(c - 2)` * sectors per cluster.

**Directory entry**, 32 bytes:

| Offset | Size | Contents |
|---|---|---|
| 00h | 8 + 3 | name and extension, padded with spaces |
| 0Bh | 1 | attributes: 01 read only, 02 hidden, 04 system, 08 volume label, 10h directory, 20h archive |
| 16h | 2 | time: hour (5 bits), minute (6), seconds / 2 (5) |
| 18h | 2 | date: year - 1980 (7 bits), month (4), day (5) |
| 1Ah | 2 | first cluster |
| 1Ch | 4 | size in bytes |

A first byte of 00h ends the list, E5h marks a deleted file, 05h stands for a real E5h. A subdirectory is a file of
such entries, starting with `.` and `..`. Use the handle functions (3Ch-42h); the old FCB functions cannot use paths.

## Floppy formats

| Format | Sides | Tracks | Sectors | Cluster | FAT sectors | Root entries | Media byte | Total sectors |
|---|---|---|---|---|---|---|---|---|
| 160 KB 5.25" | 1 | 40 | 8 | 1 | 1 | 64 | FEh | 320 |
| 180 KB 5.25" | 1 | 40 | 9 | 1 | 2 | 64 | FCh | 360 |
| 320 KB 5.25" | 2 | 40 | 8 | 2 | 1 | 112 | FFh | 640 |
| 360 KB 5.25" | 2 | 40 | 9 | 2 | 2 | 112 | FDh | 720 |
| 720 KB 3.5" | 2 | 80 | 9 | 2 | 3 | 112 | F9h | 1440 |
| 1.2 MB 5.25" | 2 | 80 | 15 | 1 | 7 | 224 | F9h | 2400 |
| 1.44 MB 3.5" | 2 | 80 | 18 | 1 | 9 | 224 | F0h | 2880 |

Two FATs in each. A 2.88 MB disk has 36 sectors a track. Drives turn at 300 rpm, except 1.2 MB drives at 360 rpm.
Special formatters (for example 2M) fit about 820 KB on a 360 KB disk, 1476 on 1.2 MB, 984 on 720 KB and 1804 on
1.44 MB with larger sectors; such disks need a resident driver to be read, so do not use them for releases.

## IDE hard disks

Use the BIOS unless you write a driver. First controller ports:

| Port | Read | Write |
|---|---|---|
| 1F0h | data (16-bit) | data |
| 1F1h | error | write precompensation |
| 1F2h, 1F3h | sector count, sector number | same |
| 1F4h, 1F5h | cylinder low, high | same |
| 1F6h | drive and head: A0h drive 0, B0h drive 1, plus head in bits 0-3 | same |
| 1F7h | status | command |

Status bits: 80h busy, 40h ready, 20h write fault, 10h seek done, 08h data wanted, 01h error. Commands: 20h read,
30h write, ECh identify drive. Identify returns 256 words: word 1 cylinders, 3 heads, 6 sectors per track, 10-19
serial number, 23-26 firmware, 27-46 model (text with the two bytes of each word swapped). Put a time limit on every
wait. The BIOS geometry may differ from what the drive reports (translation).

## CD-ROM (MSCDEX)

A CD is read through a device driver plus MSCDEX, which makes it an ordinary read-only DOS drive. Data sectors are
2048 bytes. Discs use ISO 9660, or the earlier High Sierra format; names should be 8.3 for DOS.

| `AX` on int 2Fh | Function |
|---|---|
| 1500h | `BX` = number of CD drives (0 if none or no MSCDEX), `CX` = first drive letter (0 = A) |
| 150Bh | is drive `CX` a CD drive (`BX` returns ADADh, `AX` non-zero if so) |
| 150Ch | MSCDEX version in `BX` (major, minor; 2.0 and later) |
| 150Dh | list of CD drive letters to `ES:BX` |
| 150Fh | directory record of a path |
| 1510h | send a request to the CD driver (`CX` drive, `ES:BX` request header) |

Audio and drive control go through 1510h with device driver commands: 3 and 12 (IOCTL input and output: track list,
head position, volume, eject, lock), 128 read sectors, 131 seek, 132 play, 133 stop, 136 resume. Play returns at once;
the busy bit in the status shows that music is still playing. Stop the music before your program exits.

Positions are a sector number or "Red Book" minutes, seconds and frames (75 frames a second):
`sector = minute * 4500 + second * 75 + frame - 150`.
