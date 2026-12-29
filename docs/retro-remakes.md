# New machines for old friends

This page is a companion to [The machines ClassicStudio builds for](machines.md). That page tells the story of the
original computers. This one lists **modern remakes, recreations and new hardware** that bring them back.

**Links checked on 28 December 2026**, and those for the Apple II, Acorn, Amstrad CPC, TRS-80 and MSX
on 29 December 2026. Products, prices and stock change quickly, so see the maker's own site before
you decide. A listing here is not an endorsement, ClassicStudio has no connection with these makers, and nobody has
tested ClassicStudio programs on these products unless a platform page says so.

## Makers: have your product tested

Do you make one of these products, or something like it, and would you like it tested with ClassicStudio? You are
welcome to contact me about sending it in: open an issue on the
[ClassicStudio issue page](https://github.com/qwertybob1978/ClassicStudio/issues). Please do not put a postal address or
other private details in the issue.

- I add the product to my testing environment (CI/CD), and once testing passes I mark it here as **supported and tested**.
- ClassicStudio is a hobby project, so this can take a few weeks.
- Hardware that is sent in is **not returned**.
- I prefer to receive **two** of each, one as a spare: things will break.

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
screen of the Commodore 128.

## Apple II

| Maker | What they make | Website |
|---|---|---|
| ReActiveMicro | Expansion cards, accelerators, sound cards and FPGA hardware | [reactivemicro.com](https://www.reactivemicro.com/) |
| Big Mess o' Wires | Floppy Emu, the Yellowstone disk controller, USB adapters | [bigmessowires.com](https://www.bigmessowires.com/) |
| a2heaven | FASTChip accelerator, VGA adapters, RAM expansions | [a2heaven.com](https://www.a2heaven.com/) |
| Garrett's Workshop | RAM and ROM expansion | [garrettsworkshop.com](https://garrettsworkshop.com/) |
| Joe's Computer Museum | HDMI, power supply and interface hardware (not checked: the site refused automated access) | [jcm-1.com](https://jcm-1.com/) |
| A2FPGA | FPGA card with HDMI output, sound and emulated peripherals; the multicard was listed at US$149.99 | [a2fpga.com](https://a2fpga.com/multicard) |
| AppleSqueezer | FPGA accelerator for the Apple IIgs | [applesqueezer.com](https://applesqueezer.com/) |
| A2 Retro Systems | Uthernet network cards | [a2retrosystems.com](https://a2retrosystems.com/) |

More hardware lists: [A2Central](https://a2central.com/resources/hardware/) and
[What is the Apple IIGS?](https://www.whatisthe2gs.com/hardware/).

## Acorn: BBC Micro, Master, Electron and Archimedes

Check that a product fits your model.

| Maker or project | What they make | Website |
|---|---|---|
| PiTubeDirect | A Raspberry Pi as second processor for the BBC Micro: 6502, Z80, ARM, 32016 and more | [PiTubeDirect on GitHub](https://github.com/hoglet67/PiTubeDirect), [article](https://magazine.raspberrypi.com/articles/pitubedirect) |
| RetroClinic | Hardware upgrades for the BBC Micro and other Acorn machines (the site's certificate failed the check) | [retroclinic.com](https://www.retroclinic.com/) |
| Stardot | A community with hardware projects and discussion | [stardot.org.uk](https://www.stardot.org.uk/) |
| RISC OS Open | RISC OS itself; software rather than hardware | [riscosopen.org](https://www.riscosopen.org/) |

## Amstrad CPC

| Maker or project | What it does | Website |
|---|---|---|
| PicoCPC, by Stéphane Plantard | RP2350 board: memory expansion, floppy controller and ROM emulation, extra sound (the article refused automated access) | [raspberrypi.com](https://www.raspberrypi.com/news/picocpc-custom-board/) |
| ULIfAC, by ikonsgr | USB storage and disk images, memory expansion, optional Wi-Fi; depends on the CPC model and adapter | [jungsi.de](https://www.jungsi.de/en/ulifac-schneider-cpc/) |
| GALEX 8i1 | RP2350B multi-function expansion, announced in June 2026; check what is available | [amstradpower.es](https://amstradpower.es/galex-8i1-una-ambiciosa-expansion-todo-en-uno-para-amstrad-cpc-que-apuesta-por-almacenamiento-ram-rom-wifi-y-mucho-mas/) |
| ÍBERO | FPGA expansion in development; HDMI, networking and more were still plans in November 2026 | [amstrad.com.es](https://amstrad.com.es/ibero-004-fpga-nuevo-camino-del-amstrad-cpc) |

## TRS-80

| Maker or project | What they make | Website |
|---|---|---|
| Bartlett Labs | M3SE for the Model III, 4, 4D and 4P: CompactFlash, Ethernet, SVGA, clock and joystick | [M3SE](https://bartlettlabs.com/M3SE/) |
| Bartlett Labs | MIRE, a replacement expansion interface, and MISE, an expander with storage, Ethernet and video, both for the Model I | [MIRE](https://bartlettlabs.com/MIRE/), [MISE](https://bartlettlabs.com/MISE/) |
| Ian Mavric and Frédéric Vecoven | FreHD: a hard disk emulator on an SD card for the Model I, III and 4 | [trs-80.com](https://www.trs-80.com/sub-repairs-parts-hard-drive.htm) |
| Lo-tech | IDE and CompactFlash adapters for the Model III, 4 and 4P | [lo-tech.co.uk](https://www.lo-tech.co.uk/) |
| RetroStack | Recreated circuit boards and expansion interfaces. The Model I Expansion Interface revision D (July 2026) was marked not yet verified on hardware (that post refused automated access) | [RetroStack](https://www.patreon.com/RetroStack), [revision D](https://www.patreon.com/RetroStack/posts/trs-80-model-1-d-162928605) |
| TRS80MXS | Modular expansion system | [TRS80MXS on GitHub](https://github.com/calphool/TRS80MXS) |

## MSX: MSX, MSX2, MSX2+ and turbo R

Check which MSX generations and slots a product supports.

| Maker or project | What it is | Website |
|---|---|---|
| RBSC (Russian Bear Service Crew) | Carnivore2 and Carnivore2+ cartridges with storage, memory and sound; diagnostic and interface cartridges. Hardware files are published | [projects](https://rbsc.su/en/completed_projects/), [Carnivore2](https://github.com/RBSC/Carnivore2), [Carnivore2+](https://github.com/RBSC/Carnivore2Plus) |
| RBSC OmniSCC (September 2026) | RP2040 cartridge: 16 MB flash, ROM loading, SCC sound, floppy images. Board files and firmware are published, with limits on commercial use | [OmniSCC](https://github.com/RBSC/OmniSCC), [news](https://www.msx.org/news/en/a-new-versatile-cartridge-from-rbsc-is-out-meet-the-omniscc) |
| 8bits4ever | SuperSoundSD (October 2026): FPGA sound with SD storage, RAM mapper and ROM loading; a first batch was announced at about €150 without shipping | [SuperSoundSD](https://www.msx.org/news/en/supersoundsd) |
| 8bits4ever | SX-2, an FPGA MSX2+ compatible computer with cartridge slots and microSD | [SX-2](https://www.msx.org/wiki/8bits4ever_SX-2) |
| The Retro Hacker | PicoVerse 2040 and 2350 multi-function cartridges | [comparison by the maker](https://theretrohacker.com/comparing-the-current-multi-carts-for-the-msx/) |
| Jeroen Taverne | MSX Pico+ cartridge | [same comparison](https://theretrohacker.com/comparing-the-current-multi-carts-for-the-msx/) |
| F. Belavenuto | SDMapper storage and RAM cartridge | [same comparison](https://theretrohacker.com/comparing-the-current-multi-carts-for-the-msx/) |
| Fabrice (Fabf) | MSX³ / MSX Cube: a small One-Chip MSX2+ with microSD and SCC and FM sound, without a cartridge slot | [forum thread](https://www.msx.org/forum/msx-talk/hardware/msx3) |

More news: [MSX Resource Center, hardware](https://www.msx.org/topics/hardware).

## For studying hardware design

| Platform | Project | Why look at it |
|---|---|---|
| Apple II | A2FPGA | Open-source FPGA development |
| Apple II | Garrett's Workshop | Memory and ROM hardware |
| Acorn | PiTubeDirect | Processor and bus interfacing |
| Amstrad CPC | PicoCPC and ÍBERO | Microcontroller expansion, and FPGA design in progress |
| TRS-80 | Bartlett Labs and RetroStack | Multi-function expansion, and reconstructed boards with KiCad designs |
| TRS-80 | FreHD | Storage and disk emulation |
| MSX | RBSC | Open hardware and multi-function cartridge design |
| MSX | 8bits4ever | FPGA sound and complete MSX systems |
| MSX | The Retro Hacker | RP2040 and RP2350 cartridges |

"Open source" means that some of the schematics, board files, firmware or code are published: check each project and its
licence. Buying from the Netherlands (VAT, shipping, customs and EU stock) has not been checked for these products.

## What is missing 

This list cannot be complete. If you know a product that belongs here, add it with a link to its maker and
the date you checked it.

To see the originals, visit the [HomeComputerMuseum](https://www.homecomputermuseum.nl/en/) in Helmond.
