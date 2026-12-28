# ClassicStudio

ClassicStudio is a Windows WPF IDE for writing C programs and games for classic computers. It provides
one workspace format, visual editors for applications and games, and a Build & Run workflow for each supported target.

The project grew out of the author's interest in programming the machines in their retro collection.
The example games illustrate game archetypes with small, editable projects that you can use to learn or
start a new game. Contributions and forks are welcome. [Support the project](https://www.paypal.com/donate/?hosted_button_id=JGSPTGV6QTP8W)
Note: scroll all the way down to see part of my collection 😉

**[Take the courses](docs/courses/README.md)**: six free courses built on ClassicStudio: C, RetroBASIC, FreeRTOS, game design, requirements and testing, and C++ with object-oriented design.

**[Watch the videos](https://www.youtube.com/@qwertybob1978)**: ClassicStudio on YouTube.

**[Download ready-to-run images](output/README.md)**: disks, cartridges and tapes of the examples, one folder per machine.

## What you can make

| Kind of program | Examples | Where |
|---|---|---|
| [Games](#games) | Puzzle, action, arcade, strategy, simulation, sports, management, adventure, role playing, board, card and casino games | Every platform, as far as its memory and screen allow |
| [Desktop applications](#desktop-applications) | Forms with events, word processor, spreadsheet, small utilities | Macintosh, Amiga, Atari ST, Acorn, PC, Commodore and other 8-bit machines |
| [Music](#music) | SID, MOD and PC trackers, music players, sound tutorials | Commodore, Amiga, Atari ST, Macintosh, Acorn, PC |
| [Window systems](#window-systems) | A multitasking desktop that the program boots into | MS-DOS PCs, Amiga 500 and 1200 |
| Text and BASIC programs | Console programs in C; [RetroBASIC](docs/retrobasic-reference.md) with windows, menus and events | Most computers (not the consoles) |
| Connected programs | Two-machine games over a null-modem cable, file transfer and debugging over serial | Machines with a serial port ([guide](docs/serial-link.md), [RetroLink](docs/retrolink-plan.md)) |

### Games

The example games are small, editable projects: levels, sprites, tiles, rules and texts are asset files with their own
editors. One game is built for many machines, with art drawn for each screen.

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/games/depot-amiga-1200.png" width="280" alt="Depot Shift, a box pushing puzzle, on an Amiga 1200"><br><sub>Depot Shift, a box pushing puzzle, on an Amiga 1200</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/games/depot-c64.png" width="280" alt="The same puzzle on a Commodore 64"><br><sub>The same puzzle on a Commodore 64</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/games/depot-mac-plus.png" width="280" alt="On a Macintosh Plus, with its own 1-bit art"><br><sub>On a Macintosh Plus, with its own 1-bit art</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/overview/mars-conquest-hercules.png" width="280" alt="Mars Conquest, a real time strategy campaign, on Hercules graphics"><br><sub>Mars Conquest, a real time strategy campaign, on Hercules graphics</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/ridgefall-dos-vga.png" width="280" alt="Ridgefall, a first person shooter for MS-DOS VGA (386)"><br><sub>Ridgefall, a first person shooter for MS-DOS VGA (386)</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/overview/thistle-raid-dos-vga.png" width="280" alt="Thistle Raid, a diagonal bomber, on MS-DOS VGA"><br><sub>Thistle Raid, a diagonal bomber, on MS-DOS VGA</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/lantern-reach-hercules.png" width="280" alt="Lantern Reach, wireframe space trading and combat, on Hercules"><br><sub>Lantern Reach, wireframe space trading and combat, on Hercules</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/megadrive-sunset-circuit-play.png" width="280" alt="Sunset Circuit, a racing game, on the Sega Mega Drive"><br><sub>Sunset Circuit, a racing game, on the Sega Mega Drive</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/nes-starfall-guard.png" width="280" alt="Starfall Guard, a shooter, on the Nintendo NES"><br><sub>Starfall Guard, a shooter, on the Nintendo NES</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/gameboy-color-ember-ledges-play.png" width="280" alt="Ember Ledges, a platform game, on the Game Boy Color"><br><sub>Ember Ledges, a platform game, on the Game Boy Color</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/lynx-comet-courier.png" width="280" alt="Comet Courier on the Atari Lynx"><br><sub>Comet Courier on the Atari Lynx</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/zx-depot-shift.png" width="280" alt="Depot Shift on a ZX Spectrum"><br><sub>Depot Shift on a ZX Spectrum</sub></td>
</tr>
</table>

Every genre has a sample with ending tests ([platforms and examples](docs/platforms-and-examples.md),
[game overview](docs/games-overview.md)). Many games also come in high resolution and in windows of the machine's own
desktop ([high-resolution matrix](docs/high-resolution-matrix.md)).

### Desktop applications

Draw a form, bind its events to C handlers and build it. A word processor and a spreadsheet are included as complete
example applications, and [LVGL](docs/developerManual.md#lvgl-support-matrix) forms run on the 16-bit and 32-bit
machines.

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/spreadsheet-amiga-1200-hires.png" width="280" alt="Spreadsheet on an Amiga 1200"><br><sub>Spreadsheet on an Amiga 1200</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/word-processor-mac-plus.png" width="280" alt="Word processor on a Macintosh Plus"><br><sub>Word processor on a Macintosh Plus</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/word-processor-atari-st-gem.png" width="280" alt="Word processor in a GEM window on the Atari ST"><br><sub>Word processor in a GEM window on the Atari ST</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/riscpc-spreadsheet.png" width="280" alt="Spreadsheet on an Acorn Risc PC (RISC OS)"><br><sub>Spreadsheet on an Acorn Risc PC (RISC OS)</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/compaq-spreadsheet.png" width="280" alt="Spreadsheet on the amber plasma screen of a Compaq Portable 386"><br><sub>Spreadsheet on the amber plasma screen of a Compaq Portable 386</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/platforms/trs80-spreadsheet.png" width="280" alt="Spreadsheet on a TRS-80 Model 4P"><br><sub>Spreadsheet on a TRS-80 Model 4P</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/gfxwin-c64-form.png" width="280" alt="A graphical form on a Commodore 64"><br><sub>A graphical form on a Commodore 64</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/commodore/dual-spreadsheet.png" width="280" alt="C128DCR dual screen: the spreadsheet on one monitor, its manual on the other"><br><sub>C128DCR dual screen: the spreadsheet on one monitor, its manual on the other</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/lvgl-examples.png" width="280" alt="Example LVGL applications in GEM windows"><br><sub>Example LVGL applications in GEM windows</sub></td>
</tr>
</table>

### Music

The **Sound** editor imports MIDI and MOD files and records from a MIDI keyboard, for one to eight SIDs on the
Commodore 64 Ultimate and for the other machines' sound chips. Trackers and players then run on the machine itself,
with [nine original synthesizer songs](docs/userManual.md#original-synthesizer-songs) to start from
([tutorial](docs/sound-tutorial.md)). Bundled MOD examples are by CityXen, used with credit
([licences](./MUSIC-EXAMPLES-LICENSES.md)).

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/music-designer-8sid.png" width="280" alt="The music designer in the IDE, arranging for eight SIDs"><br><sub>The music designer in the IDE, arranging for eight SIDs</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/sid-tracker-c128-80.png" width="280" alt="SID tracker on a Commodore 128 in 80 columns"><br><sub>SID tracker on a Commodore 128 in 80 columns</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/tracker-amiga-workbench.png" width="280" alt="MOD tracker in a Workbench window on an Amiga 500"><br><sub>MOD tracker in a Workbench window on an Amiga 500</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/mac-tune-deck.png" width="280" alt="Tune Deck player on a Macintosh Plus"><br><sub>Tune Deck player on a Macintosh Plus</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/panels-atari-st.png" width="280" alt="Tracker and Tune Deck in GEM windows on an Atari ST"><br><sub>Tracker and Tune Deck in GEM windows on an Atari ST</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/apps/riscos-tune-deck.png" width="280" alt="Tune Deck on the RISC OS desktop"><br><sub>Tune Deck on the RISC OS desktop</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/dos-panels-tracker.png" width="280" alt="Tracker window of MS-DOS Panels"><br><sub>Tracker window of MS-DOS Panels</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/dos-panels-tune-deck.png" width="280" alt="Tune Deck playing on a PC sound card"><br><sub>Tune Deck playing on a PC sound card</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/mac-tracker.png" width="280" alt="Tracker pattern view on a compact Macintosh"><br><sub>Tracker pattern view on a compact Macintosh</sub></td>
</tr>
</table>

### Window systems

**MS-DOS Panels** turns a PC into a small multitasking desktop: FreeRTOS tasks, LVGL windows, a Start menu, Task
Manager, Control Panel, File Manager and games in windows, from an 8088 to a 386 in protected mode
([user manual](docs/userManual.md#ms-dos-panels-multitasking-window-system), [design and limits](docs/dos-multitasking.md)).
**Amiga Panels** is a first edition of the same desktop that an Amiga 500 or 1200 boots from floppy, without the games
and File Manager so far ([state and plan](docs/amiga-panels.md)). The window icons are
Google's [Material Icons](platforms/dos/desktop/icons/LICENSE) (Apache 2.0).

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/dos-desktop-taskman.png" width="280" alt="MS-DOS Panels with Task Manager, Calculator, Clock and Control Panel"><br><sub>MS-DOS Panels with Task Manager, Calculator, Clock and Control Panel</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/dos-desktop-pcem-xt.png" width="280" alt="Depot Shift in a window on an emulated IBM XT"><br><sub>Depot Shift in a window on an emulated IBM XT</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/amiga-panels.png" width="280" alt="Amiga Panels on an Amiga 1200"><br><sub>Amiga Panels on an Amiga 1200</sub></td>
</tr>
</table>

## The IDE

One docking workspace holds the project, the code editor, the form designer and the asset editors. It shows only the
editors that fit the project's platform and kind, and targets without a form designer get a read-only **Review** pane.

<table>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/start-wizard.png" width="280" alt="Start window: recent projects and the New Project wizard"><br><sub>Start window: recent projects and the New Project wizard</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/ide-designer.png" width="280" alt="Form designer with the property inspector"><br><sub>Form designer with the property inspector</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/ide-code-editor.png" width="280" alt="Code editor in the dark theme"><br><sub>Code editor in the dark theme</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><img src="docs/images/terrain-editor.png" width="280" alt="Terrain editor with a 3D preview"><br><sub>Terrain editor with a 3D preview</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/ide-review.png" width="280" alt="Review pane for a target without a form designer"><br><sub>Review pane for a target without a form designer</sub></td>
<td align="center" valign="top" width="33%"><img src="docs/images/game-tests-pane.png" width="280" alt="Scripted game tests with their results"><br><sub>Scripted game tests with their results</sub></td>
</tr>
</table>

- **Edit** levels, tiles, sprites, palettes, terrain, meshes, maps, rules and data without leaving the IDE.
- **Code** with completion, parameter help and project symbols, in C and [C++](docs/userManual.md#c-files)
  ([code assistance](docs/userManual.md#code-assistance)).
- **Ask the assistant** (Claude, OpenAI or a local model); every change it makes needs your approval
  ([assistant](docs/userManual.md#the-assistant)).
- **Build, test and run** in an emulator with one command, with scripted game tests and an MCP server for AI assistants.
- **Ship**: disk, cartridge and tape images, real floppies through Greaseweazle and OpenCBM
  ([floppy hardware](docs/floppy-hardware.md)), and [video recording](docs/userManual.md#record-a-video-dos) of a program.

## C++

Programs can be written in C++98 on MS-DOS, Amiga, Atari ST, Macintosh and Acorn: no exceptions, run time type
information or standard library.

- **Games:** every portable game has a C++ edition as classes, offered by New Project as "..., C++", with the same
  assets and editors as the C game.
- **Applications:** the spreadsheet (Atari ST, Archimedes) and word processor (Atari ST) character-cell programs, the
  MS-DOS Panels template "Multitasking desktop with C++ applications" (on [PanelsPP](platforms/panelspp/README.md), our
  C++ window library) and copies of the Macintosh tutorial samples.
- **IDE:** C++ colours, code completion, signature help, Build and Run.
- **Course:** [C++ and object-oriented design](docs/courses/06-cpp/README.md), 35 chapters with tested solutions.

Not yet in C++: the graphical spreadsheet and word processor (DOS, Amiga, Macintosh), the other word processor
screens, the Macintosh and RISC OS desktop programs and the Amiga MOD tracker. Most C++ programs have been built, and
tested on the PC or under DOSBox, but not run on the other machines. The full list is in the
[C++ README](platforms/cpp/README.md). The C programs are unchanged.

## Supported platforms

Each guide lists the templates, compiler, emulator, media and how far the platform is tested.

| Platform | Toolchain | Runs in |
|---|---|---|
| **Commodore** | | |
| [Commodore 64 / 128](docs/platforms/commodore-64.md) (also [CP/M](docs/platforms/commodore-64.md#commodore-128-z80-console)) | cc65, Z88DK for CP/M | VICE |
| [Commodore 64 Ultimate](docs/platforms/commodore-64.md#commodore-64-ultimate) | cc65 | VICE or Ultimate hardware |
| [VIC-20](docs/platforms/vic-20.md), [PET](docs/platforms/commodore-pet.md), [Plus/4 and C16](docs/platforms/commodore-plus4.md) | cc65 | VICE |
| [Amiga](docs/platforms/amiga.md), [Amiga Panels](docs/amiga-panels.md) | amiga-gcc | WinUAE |
| **Apple** | | |
| [Macintosh](docs/platforms/macintosh.md) | Retro68 | Mini vMac, Basilisk II |
| [Apple II](docs/platforms/apple-ii.md) | cc65, AppleCommander | AppleWin |
| **Atari** | | |
| [Atari ST and STE](docs/platforms/atari-st.md) | m68k-atari-mintelf GCC | Hatari |
| [Atari 8-bit](docs/platforms/atari-8bit.md) | cc65 | Altirra |
| [Atari Lynx](docs/platforms/lynx.md) | cc65 | RetroArch (Handy) |
| **PC compatible** | | |
| [MS-DOS](docs/platforms/dos-pc.md) (and Compaq Portable), [MS-DOS Panels](docs/dos-multitasking.md) | Open Watcom | DOSBox-X, PCem, 86Box |
| **Acorn** | | |
| [Archimedes](docs/platforms/archimedes.md), [Risc PC and A7000](docs/platforms/archimedes.md) | GCCSDK | ArcEm, RPCEmu |
| [BBC Micro and Master](docs/platforms/bbc-micro.md) | cc65 | B-em |
| **Other home computers** | | |
| [ZX Spectrum](docs/platforms/zx-spectrum.md) | Z88DK | Fuse |
| [MSX1 and MSX2](docs/platforms/msx.md) | Z88DK | openMSX |
| [Amstrad CPC](docs/platforms/amstrad-cpc.md) | Z88DK | Caprice32 |
| [TRS-80 Model 4 and 4P](docs/platforms/trs-80.md) | Z88DK | trs80gp |
| [Exidy Sorcerer](docs/platforms/exidy-sorcerer.md), [Osborne 1](docs/platforms/osborne-1.md) | Z88DK | MAME (your own ROMs) |
| [Oric Atmos and Telestrat](docs/platforms/oric.md) | cc65 | Oricutron (not run) |
| **Consoles and handhelds** | | |
| [Nintendo NES](docs/platforms/nes.md) | cc65 | Mesen |
| [Game Boy and Game Boy Color](docs/platforms/gameboy.md) | GBDK-2020 | SameBoy |
| [Sega Master System and Game Gear](docs/platforms/sega.md) | Z88DK | Mesen |
| [Sega Mega Drive](docs/platforms/megadrive.md) | SGDK | BlastEm |

<table>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/images/games/depot-apple2.png" width="210" alt="Apple IIe"><br><sub>Apple IIe</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/atari-depot-shift.png" width="210" alt="Atari 8-bit"><br><sub>Atari 8-bit</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/archimedes-depot-shift.png" width="210" alt="Acorn Archimedes"><br><sub>Acorn Archimedes</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/vic20-depot-shift.png" width="210" alt="Commodore VIC-20"><br><sub>Commodore VIC-20</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/pet-depot-shift.png" width="210" alt="Commodore PET"><br><sub>Commodore PET</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/msx1-cellar-chase.png" width="210" alt="MSX1"><br><sub>MSX1</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/sorcerer-depot-shift.png" width="210" alt="Exidy Sorcerer"><br><sub>Exidy Sorcerer</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/images/platforms/sms-cellar-chase.png" width="210" alt="Sega Master System"><br><sub>Sega Master System</sub></td>
</tr>
</table>

## Technologies covered

| Area | What is covered |
|---|---|
| Processors | 6502 family, Z80, 68000 family, x86 (8088 and NEC V20 to 386, with 8087 or 80387 options), ARM, the Game Boy CPU |
| Languages | C for every target, following a [coding standard](docs/coding-standard.md); RetroBASIC translated to C |
| Operating systems and kernels | System 7, AmigaOS, GEM, RISC OS, MS-DOS, CP/M, FreeRTOS |
| User interfaces | Native windows (Macintosh, Workbench, GEM, Wimp), LVGL, own window systems, text mode, character graphics |
| Graphics | 1-bit, Hercules, CGA, EGA, VGA and SVGA; VIC-II, VDC, Amiga OCS and AGA; tile and sprite hardware of the consoles |
| Sound | SID (up to eight), Paula, YM2149, PC speaker, AdLib, Sound Blaster and Gravis UltraSound, Macintosh and RISC OS sound |
| Memory and hardware | Banked and expanded memory (EMS), [PicoMEM](docs/userManual.md#extended-pc-support-picomem-and-ems), C64 REU, dual screen C128 |
| Communication | Serial links, null-modem cables with [wiring diagrams](docs/serial-link.md), RetroLink, serial agent |
| Media | ADF, D64/D71/D81, ATR, DSK, ST/MSA, HFS and cartridge images; physical floppy writing |

Most of this has been checked in emulators, not on real machines. The [compatibility matrix](docs/compatibility-matrix.md)
says what has been run where, and [open work](docs/open-work.md) lists what has not.

## Get started

1. Run the ClassicStudio Windows x64 setup. It installs for the current user; the self-contained setup includes the
   .NET 10 runtime, the other one needs it installed.
2. Choose **Help > Install tools**, or run `scripts/windows/install-tools.ps1`, to get compilers and emulators and set
   their paths ([installing tools](docs/installing-tools.md)). It downloads no ROMs or system disks of its own, though some
   emulator releases include machine ROMs ([ROMs and licensed media](docs/roms-and-media.md)).
3. **File > New**, pick a machine and a template, and press **Build & Run**.

To try an example without building it, take a ready image from [output/](output/README.md). To build the IDE from
source, see the [developer manual](docs/developerManual.md#build-the-windows-installer).

| For | Read |
|---|---|
| Using the IDE | [Getting started](docs/getting-started.md), [user manual](docs/userManual.md), [tutorials](tutorial/README.md) |
| Learning to program | [Six courses](docs/courses/README.md), by Maarten Roest; reuse with credit ([licence](docs/courses/LICENSE.md)) |
| How it works | [Developer manual](docs/developerManual.md), [development and validation](docs/development.md) |
| About the old machines | [The machines](docs/machines.md), with a timeline |
| Everything else | The [documentation index](docs/README.md) |

## CICD Setup

I always prefer hardware-in-the-loop testing on projects next to simulator tests. For this project, which is all about fun, I am building this setup, see picture. The C128D's are equipped with Gideons Ultimate 64 cartridges, and as much as possible equipment is connected over a serial cable. (Mac has RS422, Ultimate 64 (Cartridge) has Ethernet, PC has RS-232) Not on the picture yet are my Apple II/e machines, Compaq 386 Luggable and TRS-80 Model 4P. 

![Continuous integration and delivery for retro platforms](docs/images/CICDRetro.jpeg)


## License

This repository is licensed under GNU GPLv3; see [LICENSE](LICENSE). Projects, templates, examples and tutorial samples
created with the IDE carry a GPLv3 header comment in each source file and a `LICENSE-NOTICE.md` in the project root.

This project is released under GPLv3.

Commercial licensing options are available from the copyright holder.
The existence of the GPLv3 version does not limit the copyright holder's
right to grant separate commercial licenses under different terms.
