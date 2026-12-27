# DOS reference code

Old, freely released DOS source code, kept for study and as a starting point. **Nothing here is built or shipped.** It
is as it was found: most of it predates current compilers and will not build unchanged. Only source and text files
were copied; libraries, object files and programs were left out.

Code taken from here into ClassicStudio keeps the author's name and notice.

| Folder | What it shows | Possible use | Notice in the files |
|---|---|---|---|
| `snippets/SERIAL.C`, `SERIAL.H` | interrupt-driven UART driver (Thunderbird Software, Scott Andrews) | RetroLink, DOS serial | "Released to the Public Domain" |
| `snippets/MODEMIO.C`, `MODEMIO.H` | interrupt-driven modem input with XON/XOFF (Curtis Paris); includes `portable.h`, which is not copied because it states no terms | DOS serial | "released to the Public domain" |
| `snippets/JOYSTICK.C` | reading the game port (Bob Stout) | game input | "Public domain demo" |
| `snippets/BRESNHAM.C` | lines and circles in mode 13h (Brian Dessent) | teaching | "Public Domain" |
| `snippets/CRC_32.C` | CRC-32 (Gary S. Brown) | link protocol, file checks | "Copyright (C) 1986 Gary S. Brown. You may use this program ... as desired without restriction" |
| `snippets/SET_HGC.ASM` | Hercules 6845 setup (Oliver Reubens) | Hercules mode | "placed into the PublicDomain" |
| `dflat` | D-Flat text-mode windows, menus, dialogs (Al Stevens) | ideas for the window system; course reading | "public domain code ... without restriction" |
| `modex-asm` | Mode X library (Matt Pritchard), version 1.00 | 320 x 240 games | "donated to the public domain"; credit requested |
| `modex-intro` | introduction to Mode X with source (Ztiff Zox Softwear) | teaching | "donated to the public domain" |
| `soundblaster` | Sound Blaster playback in protected mode | digital sound in the 386 build | "in the public domain" |
| `fmplay` | AdLib / Sound Blaster FM library | OPL code | "This code is public domain" |
| `ctask` | preemptive multitasking kernel (Thomas Wagner) | compare with our FreeRTOS DOS port | "unrestricted public domain" |
| `exec-swap` | starting a program while swapping the caller out (Thomas Wagner) | loading programs from disk | "Unrestricted Public Domain" |
| `compression` | LZSS and arithmetic coding (Okumura) | asset compression | "Use, distribute, and modify this program freely" |

Left out on purpose: `LZHUF.C` (non-commercial use only) and the Mode X editors (not public domain). `compression/README`
and `COPYRIGH.T` still mention `LZHUF.C`.

The files come from two compilation CDs of the 1990s ("Point Programming Vol.1" and a DOS game programming CD). The
notices above are the authors' own; the CDs' terms for their other contents do not apply to these packages.
