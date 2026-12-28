# New machines for old friends

This page is a companion to [The machines ClassicStudio builds for](machines.md). That page tells the story of the
original computers. This one lists **modern remakes, recreations and new hardware** that bring them back.

**Links checked on 28 December 2026.** Products, prices and stock change quickly, so see the maker's own site before
you decide. A listing here is not an endorsement, ClassicStudio has no connection with these makers, and nobody has
tested ClassicStudio programs on these products unless a platform page says so.

## Kinds of remake

| Kind | What it is |
|---|---|
| Emulation console | A small modern computer in a retro case that runs the old software in an emulator |
| FPGA recreation | A chip that is configured to behave like the old circuits |
| New hardware in the old design | A new motherboard, computer or kit built the way the original was |
| Add-on | New hardware for an original machine: storage, speed, video |

## Commodore 8-bit

| Product | Kind | Website |
|---|---|---|
| Commodore 64 Ultimate and C64C case, from the revived Commodore brand | FPGA recreation | [commodore.net](https://commodore.net/computer/) |
| 1541 Ultimate-II+ cartridge and Ultimate 64 board, by Gideon Zweijtzer. ClassicStudio has a [Commodore 64 Ultimate platform](platforms/commodore-64.md#commodore-64-ultimate) | Add-on and FPGA recreation | [ultimate64.com](https://ultimate64.com/) |
| MEGA65, built on the design of the never released Commodore 65, with C64 compatibility | FPGA recreation | [mega65.org](https://mega65.org/) |
| THEC64, THEC64 Mini and THEVIC20 | Emulation console | [retrogames.biz](https://retrogames.biz/products/) |
| C64 Reloaded motherboard and Turbo Chameleon 64 cartridge, by Individual Computers | New hardware and add-on | [shop.icomp.de](https://shop.icomp.de/en/shop.html) |
| SD2IEC, Kung-Fu Flash and the Penultimate+ VIC-20 cartridge | Add-on | [tfw8b.com](http://www.tfw8b.com/) |
| New VIC-20 cartridges and fixes, by Tynemouth Software | Add-on | [blog.tynemouthsoftware.co.uk](https://blog.tynemouthsoftware.co.uk/) |

## Commodore Amiga

| Product | Kind | Website |
|---|---|---|
| THEA1200, a full-size reimagining of the Amiga 1200, and THEA500 Mini | Emulation console | [retrogames.biz](https://retrogames.biz/products/) |
| Apollo boards and the Vampire stand-alone computer | FPGA recreation and accelerator | [apollo-computer.com](https://www.apollo-computer.com/) |
| PiStorm, an open-source replacement for the 68000 processor using a Raspberry Pi | Add-on | [PiStorm on GitHub](https://github.com/captain-amygdala/pistorm) |
| ACA accelerators and memory expansions, by Individual Computers | Add-on | [shop.icomp.de](https://shop.icomp.de/en/shop.html) |

## Sinclair and Atari

| Product | Kind | Website |
|---|---|---|
| ZX Spectrum Next | FPGA recreation | [specnext.com](https://www.specnext.com/) |
| The Spectrum | Emulation console | [retrogames.biz](https://retrogames.biz/products/) |
| THE400 Mini and THE 800XL (Atari 8-bit) | Emulation console | [retrogames.biz](https://retrogames.biz/products/) |
| divMMC Future storage for the Spectrum | Add-on | [tfw8b.com](http://www.tfw8b.com/) |
| Atari 2600+ and related consoles (not checked: the site refused automated access) | Console | [atari.com](https://atari.com/) |

## MSX, IBM PC compatibles and other computers

| Product | Kind | Website |
|---|---|---|
| Omega, an open-source MSX2-compatible computer | New hardware in the old design | [Omega on GitHub](https://github.com/skiselev/omega) |
| NuXT, a new Turbo XT motherboard, with XT-IDE and memory cards | New hardware in the old design | [monotech.fwscart.com](https://monotech.fwscart.com/) |
| Altair-Duino, an Altair 8800 kit | Recreation kit | [adwaterandstir.com](https://adwaterandstir.com/altair/) |
| PiDP-8, PiDP-10, PiDP-11 and PiDP-1: replicas of DEC minicomputer front panels | Recreation kit | [obsolescence.dev](https://obsolescence.dev/) |

## New computers in the spirit of the 1980s

These are not remakes of one machine. They are new designs that feel like it.

| Product | Website |
|---|---|
| Foenix 65816 and 32-bit computers. The original Foenix shop closed in 2026; its notice says where the line continues | [c256foenix.com](https://c256foenix.com/) |
| Commander X16 | [commanderx16.com](https://www.commanderx16.com/) |

## Consoles and handhelds

| Product | Kind | Website |
|---|---|---|
| Analogue Pocket, Analogue 3D, Super Nt and Mega Sg | FPGA recreation | [analogue.co](https://www.analogue.co/) |
| Chromatic (Game Boy and Game Boy Color) and M64 | FPGA recreation | [modretro.com](https://modretro.com/) |
| Evercade consoles and Super Pocket handhelds with licensed game cartridges | Emulation console | [evercade.co.uk](https://www.evercade.co.uk/) |
| MiSTer, a community FPGA project that recreates many computers and consoles (not checked: the site refused automated access) | FPGA recreation | [misterfpga.org](https://misterfpga.org/) |

# Old machine revival: add-ons for original hardware

The first part of this page is about new machines. This part is about **keeping an original one alive**. Disk drives
wear out, floppy disks fade and new screens no longer accept old video signals. A small board, often built around a
Raspberry Pi Pico or an FPGA, can give an old computer storage on an SD card, a picture on a modern monitor, more
memory or a new sound card, and you can usually take it out again and leave the machine as it was.

## Safety first

> **Do not switch on, and do not open, a very old machine before you know it is safe.**
>
> - **Screens with a picture tube** (monitors, televisions and all-in-one computers such as the compact Macintosh or
>   the PET) can hold a **dangerous, possibly lethal, high voltage** long after they are unplugged.
> - **Power supplies** carry mains voltage. Old capacitors dry out, leak or burst. A faulty supply can give you a
>   shock, start a fire or destroy the computer it feeds.
> - **Batteries** on old boards can leak and eat the copper tracks.
>
> Most old power supplies need **preventive maintenance or repair (a "recap", new capacitors) before use**. Have this
> done by a trained technician or by the [HomeComputerMuseum](https://www.homecomputermuseum.nl/en/).

## Before you plug in an add-on

Check that it fits your exact model and board revision, fit it with the power off, and follow the maker's
instructions. A wrong or wrongly fitted board can damage a machine that cannot be replaced.

"Pico" below means that the board uses a Raspberry Pi Pico or its chips (RP2040, RP2350).

## Picture on a modern screen

| Add-on | For | Output and technique | Website |
|---|---|---|---|
| VIC-II Kawari, replaces the video chip | Commodore 64 | DVI/HDMI, RGB or the original signals; FPGA | [vicii-kawari](https://github.com/randyrossi/vicii-kawari) |
| C64 Video Enhancement | Commodore 64 | Component (YPbPr) or RGB, not HDMI; FPGA | [C64-Video-Enhancement](https://github.com/c0pperdragon/C64-Video-Enhancement) |
| A2DVI video card | Apple II, IIe | DVI/HDMI; Pico | [A2DVI](https://github.com/ThorstenBr/A2DVI-Firmware) |
| RGBtoHDMI | BBC Micro, Electron | HDMI; Raspberry Pi Zero | [RGBtoHDMI](https://github.com/hoglet67/RGBtoHDMI) |
| RGB2HDMI boards as sold in a shop | Amiga 500, 500+, 600 | HDMI | [amigastore.eu](https://amigastore.eu/) |
| ST2VGA adapters | Atari ST family | VGA | [sidecartridge.com](https://sidecartridge.com/) |
| Scalers: RetroTINK, OSSC | Consoles and computers with analogue video | HDMI from the machine's own signal; nothing to fit inside | [retrotink.com](https://www.retrotink.com/), [videogameperfection.com](https://videogameperfection.com/) |

## Storage

| Add-on | For | What it does | Website |
|---|---|---|---|
| BlueSCSI (Pico chips) | Macintosh, Amiga, Atari and other SCSI machines | SD card in place of SCSI drives | [bluescsi.com](https://bluescsi.com/) |
| ZuluSCSI | SCSI machines | SD card in place of SCSI drives; some models use Pico chips | [zuluscsi.com](https://zuluscsi.com/) |
| PicoIDE (Pico) | PCs with IDE | Emulates CD-ROM and hard disks; pre-order when checked | [picoide.com](https://picoide.com/) |
| Gotek with FlashFloppy | Many machines with floppy drives | Disk images on a USB stick in place of a floppy drive | [flashfloppy](https://github.com/keirf/flashfloppy) |
| Greaseweazle | Any computer's floppy disks, read on a modern PC | Saves and writes old floppy disks | [greaseweazle](https://github.com/keirf/greaseweazle) |
| HxC, SIO2SD, UltraSatan, DivMMC and more, sold by Lotharek | Atari, Amiga, Commodore, Spectrum, Amstrad, PC | Storage add-ons | [lotharek.pl](https://www.lotharek.pl/) |

## Memory, sound, network and multi-function boards

| Add-on | For | What it does | Website |
|---|---|---|---|
| PicoMEM (Pico) | IBM PC and compatibles with ISA slots | EMS and other memory, disk access from SD or USB, sound. ClassicStudio can use it, see the [MS-DOS page](platforms/dos-pc.md) | [ISA-PicoMEM](https://github.com/FreddyVRetro/ISA-PicoMEM) |
| PicoGUS (Pico) | DOS PCs with ISA slots | Gravis Ultrasound, Sound Blaster and other sound cards, CD-ROM | [picogus](https://github.com/polpo/picogus) |
| SIDKick pico (Pico) | Commodore 64 and 128 | Replaces the SID sound chip | [SIDKick-pico](https://github.com/frntc/SIDKick-pico) |
| Sidekick64 (Raspberry Pi) | C64, C128, C16, Plus/4, VIC-20 | Cartridge with memory expansion, SIDs, MIDI and more | [Sidekick64](https://github.com/frntc/Sidekick64) |
| A2Pico (Pico) | Apple II slots | Open platform for slot cards: serial, mouse, sound | [a2pico](https://github.com/oliverschmidt/a2pico) |
| SidecarTridge (Pico chips) | Atari ST family, some Amigas | Multi-device cartridge, ROMs, hard disk | [sidecartridge.com](https://sidecartridge.com/) |
| FujiNet | Atari 8-bit, Apple II, Commodore, Spectrum, CoCo and others | Disk emulation and Wi-Fi network | [fujinet.online](https://fujinet.online/) |
| TRS-80 and Sorcerer hardware projects by RetroStack | TRS-80, Exidy Sorcerer | Replacement parts and boards | [RetroStack](https://github.com/RetroStack) |

Not yet on the list because no maker's page has been checked: modern video output for the VIC-20 and for the 80-column
screen of the Commodore 128, and add-ons for MSX and Amstrad CPC.

## What is missing

This list cannot be complete, and machines such as the Apple II, the Acorn computers, the Amstrad CPC and the TRS-80
have new hardware that is not listed yet. If you know a product that belongs here, add it with a link to its maker and
the date you checked it.

To see the originals, visit the [HomeComputerMuseum](https://www.homecomputermuseum.nl/en/) in Helmond.
