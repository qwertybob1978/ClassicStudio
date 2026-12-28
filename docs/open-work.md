# Open work

The open items collected from the project's documents on 2026-12-25, with their progress. Tick an item when it is done, and
update the document it came from in the same change.

Marks: `[x]` done, `[~]` in progress, `[ ]` open, `[!]` blocked (needs hardware, a ROM or a decision).

## Inventory of 2026-12-26

Checked against the New Project wizard (every platform, hardware and template), the documentation links, the matrices,
the example list and the reports of the finished development tasks. These are worked through first.

### End-to-end wizard run of 2026-12-26

Every template was built once on each platform, in folders with spaces in their names, and one program per platform was
run in its emulator. The bugs found are fixed. What could not be checked here:

- Acorn Archimedes and Risc PC: the RISC OS compiler is not installed, so nothing was built or run.
- Exidy Sorcerer and Osborne 1: MAME has no ROMs for these machines; the programs build.
- CP/M: the IDE has no emulator for it.
- Macintosh SE: only the Mac Plus build of Mini vMac is installed; the program ran as a Mac Plus.
- Sound was not checked in this run.
- Installer in Windows Sandbox (0.4): install, wizard, build and run of a C64 game passed.
- Tool script in Windows Sandbox (`install-tools.ps1 -All`, agreement given for the owner): 35 components installed and
  set in the IDE settings; a C64 game then built and ran with those tools only. Not installed there, because the Sandbox
  has no winget and no WSL: DOSBox 0.74-3, MinGW, Retro68, amiga-gcc and the RISC OS compiler.

### Wizard and matrix gaps

- [x] Colour Macintosh (Mac II, LC III, Color Classic, PowerBook 165c) is offered its templates in the wizard; the Mac II
  profiles build but have no emulator here.
- [x] DOS VGA and VGA 640 x 480 are no longer flagged "design and code generation only" (a designer form on them still is).
- [x] MS-DOS Panels offers VGA for the 8088, V20 and 286 (16 colours).
- [x] MS-DOS Panels on the 386 VGA has the Tracker and Tune Deck, on the FM chip and the PC speaker.
- [ ] 386 build: the digital sound card drivers (Sound Blaster mixing, UltraSound) are not ported to protected mode.
- [ ] Amiga Panels: no games, File Manager or hardware settings editor (Tracker and Tune Deck are built).
- [x] [High-resolution matrix](high-resolution-matrix.md): DOS Panels, Amiga Panels and the PCem cards are in it.
- [x] Example list (the local file `todo-examples.md`) and `output/` rebuilt with the NES, Sega and Lynx games.
- [ ] Ember Ledges has five of its six levels on the Apple II; rebuild the Acorn images once the RISC OS compiler is
  installed again.

### High-resolution windowed applications on desktops

Word processor and spreadsheet have windowed editions on the Macintosh, Amiga Workbench, GEM and the RISC OS Wimp.

- [x] Word processor and spreadsheet are offered at the high-resolution profile of each desktop (Risc PC, Archimedes,
  Amiga Workbench, colour Macintosh, Atari ST mono); not every combination has been run.
- [x] Windowed tracker and music player for RISC OS (**Tracker and Tune Deck**, run in RPCEmu and ArcEm), the Amiga
  Workbench (playlist and pattern view, no note editing; run in WinUAE on the A500 and A1200 high resolution) and the
  Macintosh (1-bit on compact Macs, colour on colour Macs; run with sound in Mini vMac and Basilisk II; a Plus redraws
  slowly while a song plays). Not run on real hardware.
- [ ] Windowed tracker and music player for GEM.
- [x] RetroLink window for the RISC OS desktop, the Amiga Workbench and the Macintosh (their own file managers serve).
  Open: it has not been tried over a serial link on RISC OS or the Macintosh; why an A500 loses bytes at 9600 baud.
- [ ] Windowed file manager and RetroLink for GEM.

### New targets and features

- [x] Compaq Portable 386 (and Portable III): amber gas plasma, 640 x 400. Games, a spreadsheet, a word processor and
  the Panels desktop (with a hardware choice of its own); all 23 games, both applications and the desktop run in 86Box,
  which Build and Run starts. Open: playing the games there, sound, a mouse, the Portable III (286) machine, a real Compaq.
  ([description](https://www.seasip.info/VintagePC/compaq3.html)). Memory layout, read from the
  [86Box emulator source](https://github.com/86Box/86Box/blob/master/src/video/vid_cga_compaq_plasma.c): segment B800h,
  80 bytes a line, four banks of 2000h bytes (line y at (y & 3) * 2000h + (y / 4) * 80), leftmost pixel in bit 7.
  Detect it by "COMPAQ" at F000:FFEAh and monitor type 4 in bits 4 to 7 of port 1BC6h. Neither source gives a BIOS
  mode number for 400 lines, so the program sets the CGA graphics mode and then the port bit.
- [~] Two-player games that work across machines: PC, C64 and Amiga pairs have played. Macintosh, Atari ST and Apple II
  pairs are still to be run (see [serial link](serial-link.md)).
- [x] A read-only **Review** pane, with a refresh control, in place of the form designer on targets without one.

### From the finished development tasks

- [ ] No game of the high-resolution rounds was played through; sound was not checked; the Atari STE profile was not run.
- [ ] Panels: no Voodoo driver, no S3 fills, no VBE linear framebuffer; sound not recorded in PCem; EMS not checked on
  the XT or 286; a third-party mouse driver not proven; Lantern Reach, Thistle Raid and Ridgefall not in windows.
- [ ] Courses: IDE menu steps not clicked through; statements about ISTQB, Scrum, Agile and the books not checked
  online; the measurements of course 3 predate the music player.
- [x] The RetroBASIC runtime build test for the Osborne 1 (failed once with z88dk on 2026-12-26; it passed when run again
  the same day).
- [ ] The IDE was not clicked through for Build & Run on MS-DOS Panels or Amiga Panels.

## Defects

- [x] The 8-SID "In the Hall of the Mountain King" tutorial (C64 Ultimate) did not build (it now plays 15 of its 18 tracks).
- [x] The two native C128 spreadsheet builds overflowed by 217 bytes (their cell-text pool is now 2,560 bytes).
- [x] Apple IIe 128K Torchlight Crypt did not link after its second floor was added (it now has one floor).
- [x] NES, Master System, Game Gear and Lynx did not offer their games in the New Project wizard.

## Videos and recording

- [x] Song videos for the C64, C128, C64 Ultimate, Amiga 500 and 1200, DOS VGA and Hercules (outside the repository).
- [x] The Mountain King video for the C64 Ultimate 8-SID edition.
- [x] Run > Record Video covered DOS only: the tracker projects for the C64, C128 and Amiga are now offered too
  ([developer manual](developerManual.md)).

## RetroBASIC and LVGL

- [~] Extend RetroBASIC to full usability, with desktop windows and LVGL statements (plan: `retrobasic-plan.md`, local).
  Done: windows, controls, menus and events (GEM, Wimp, Workbench, text; LVGL widgets on the Amiga), `SELECT CASE`,
  text files, Atari ST / Archimedes / Risc PC targets, completion, outline and renumbering.
  Open: `FORM LOAD` of designer forms, graphics and sound for games, `TYPE`, `ON ERROR`, `LONG`, floating point,
  array parameters, `IMPORT`, Macintosh target, LVGL from BASIC beyond the Amiga, run check of the RISC OS windows.
- [x] LVGL on every platform that can carry it: Macintosh, Amiga, Atari ST, Archimedes A440, Risc PC and DOS.
- [x] Five LVGL example applications on every LVGL platform (all compiled; run in Hatari, not yet clicked).
- [ ] LVGL follow-ups: send input to the programs in the emulators; run the STE, A7000 and colour Mac full-screen
  profiles; hide or port the Amiga 500 full-screen form (fails on Kickstart 1.3); New Project preview images.

## Serial link

- [x] Plan and start RetroLink: debug and control of machines with a UART ([plan](retrolink-plan.md)): protocol, IDE
  window, C agent core, and C64 and MS-DOS agents tested in emulators only.
- [ ] RetroLink agents for Amiga and Atari ST (the ST has a first, untested one in its Panels windows, the Amiga one in a
  Workbench window); move the Mac Serial Agent onto the shared core.
- [~] RetroLink agent for RISC OS in a Wimp window: built and started in RPCEmu; no data has been sent over a serial line.
- [ ] RetroLink debugger in the editor (symbols, breakpoints, step, watch); build and deploy agents from the IDE.
- [ ] KiCad serial schematics per platform, reviewed (the plan holds text drafts).
- [x] Two-machine editions of Pong Duel, Flip Fields, Kiln Circuit and Mars Conquest with wiring diagrams
  ([serial link](serial-link.md)).
- [ ] Two-player modes for Touchline Football, Starfall Guard, Canyon Strike, Sunset Circuit and Vector Arena; link
  drivers for MSX, BBC, Archimedes, ZX Spectrum and CP/M; editions for C128, Plus/4 and Atari 8-bit.
- [x] Two-machine games run on the Atari ST (Linux Hatari in WSL), the colour Macintosh (QEMU Quadra 800) and the
  Apple II (AppleWin), among themselves and against a PC ([progress](serial-link.md#progress)).
- [ ] Two-machine games on a Macintosh Plus or SE: Mini vMac has no serial port and MAME's Macintosh Plus garbles
  what it sends.
- [x] MS-DOS Mars Conquest gets the edition of its display (VGA 64 x 64 map, native Hercules).
- [x] Two-machine Mars Conquest has one map size and seed on every machine; a PC plays an Amiga.
- [!] Testing on real serial hardware (needs the owner's equipment).

## Games

- [x] Mars Conquest: six missions with their own maps; units no longer get stuck.
- [x] More levels in 18 games.
- [ ] Levels and variety for Comet Courier, Sunset Circuit, Orbit Pinball, Watershed Councils, Touchline and HCM.
- [x] Native 1-bit art for the portable games on Hercules and the compact Macintosh.
- [ ] Native 1-bit art for HCM.
- [ ] Wider colour layouts for VGA, Atari ST and Amiga.
- [ ] Atari ST: Mars build list names are cut off; the Mac Plus preview is clipped.
- [!] The Atari ST mono window editions show dithered colour art. Keep them, or remove them until they have native art?

## Desktop editions

- [x] Amiga Workbench window editions of the games, word processor and spreadsheet.
- [x] Atari ST GEM and RISC OS Wimp desktop editions; Mac menus.
- [ ] Amiga Workbench window editions of the text games.
- [ ] Check mouse, window resizing and sound of the new window editions in emulators.

## High-resolution windowed applications on desktops

- [x] Atari ST GEM: Tracker, Tune Deck with song list and a RetroLink window
  ([Atari ST](platforms/atari-st.md#tracker-and-tune-deck)); playback checked in Hatari.
- [ ] Atari ST Panels: try the menus, window move and resize, the STE profile, a floppy boot and a RetroLink connection
  (needs a pipe bridge or real hardware).
- [ ] Atari ST Panels: STE DMA sound and MOD sample playback; more than four tracks per song.

## Screenshots and downloads

- [ ] Retake stale screenshots (Depot Shift on Mac Plus and Hercules, the enlarged games, Mars previews).
- [ ] Real screenshots for the `output/` thumbnails that only have title cards.
- [ ] Rebuild `output/` from the current templates.

## MS-DOS multitasking desktop

Design and limits: [dos-multitasking.md](dos-multitasking.md).

- [x] 8088/V20 desktop with LVGL windows, menu bar, Start menu, Task Manager and Control Panel (DOSBox; PCem IBM XT).
- [x] Program memory in expanded memory (DOSBox; not run in PCem).
- [x] PC speaker, AdLib and Sound Blaster (audio checked in DOSBox only).
- [x] Depot Shift, Cellar Chase, Twenty-One, Switchboard, word processor and spreadsheet in windows.
- [x] The LVGL examples in windows.
- [x] 386 protected mode (DOS/32A) and S3 window moves (DOSBox, DOSBox-X; protected mode also PCem).
- [x] Faster 1-bit drawing on the 4.77 MHz 8088.
- [ ] The XT is still slow to lay out windows (LVGL style and layout work, not pixels).
- [ ] Static variables are not reset when a program is started again.

## Examples that do not exist yet

See the list per target in the local file `todo-examples.md` (regenerate it from `output/`).

- [ ] Too big to build: Atari 8-bit `lantern-reach` and `thistle-raid`, ZX Spectrum `lantern-reach`.
- [ ] Larger games on the 8-bit machines.

## Game types without an example

From [game progress](game-progress.md): vehicle and cockpit simulators, life simulation, sandbox, first-person dungeon,
rail shooters, networked games, hex wargames, beat-em-up, isometric action, music and rhythm.

- [ ] One example for each of these.
- [ ] More data packs for the types that have one example (sports, management, board, card and others).

## New platforms

From the platform master plan (`classicstudio-platform-master-plan.md`, local). None is started.

- [ ] ColecoVision, Cambridge Z88, SAM Coupé, Amstrad PCW, Enterprise 64/128.
- [ ] PC Engine, ZX81, Sharp MZ, NEC PC-8801, Philips P2000T.
- [ ] Memotech MTX, Tatung Einstein, Sord M5, Mattel Aquarius, VTech Laser.
- [ ] Ohio Scientific, KIM-1 / SYM-1, Altair 8800 / Sol-20.
- [ ] A named gamepad profile for the retrogames.biz controllers.

## High-resolution editions

The matrix is in [high-resolution editions](high-resolution-matrix.md).

- [x] Amiga Workbench 3.1, 640 x 512: 23 games with native art, the word processor and the spreadsheet.
- [ ] Amiga: Mars Conquest, HCM, the flight games and the LVGL form; use the spare width; Workbench 1.3 native art.
- [x] Atari ST monochrome, 640 x 400 full screen: the games with 1-bit art, the applications and text games.
- [x] Risc PC 640 x 480: the games with native art, run in RPCEmu (the earlier black screens were a screenshot fault).
- [x] RPCEmu: Touchline Football and Crypt Delve hung (the vertical blank wait did not return); fixed for all RISC OS
  programs.
- [x] DOS VGA 640 x 480: the games with native art (22 programs), run in DOSBox.
- [x] Colour Macintosh 640 x 480: 22 programs, run on the LC III profile in Basilisk II.
- [x] Archimedes 640 x 480 (A440 with VGA monitor): 23 games, run in ArcEm.
- [x] Atari ST monochrome: Lantern Reach and Thistle Raid at 640 x 400, run in Hatari.
- [ ] Atari ST: HCM (its pictures exist only as colour art).
- [ ] DOS, Risc PC, Archimedes, colour Macintosh: Mars Conquest, HCM, Lantern Reach and Thistle Raid at high resolution
  (and Ridgefall on DOS). Mars Conquest and Thistle Raid need colour art drawn at the new size; HCM needs larger source
  pictures; Lantern Reach needs native-pixel line drawing in the high-resolution backends.
- [ ] Other platforms: MSX2, Apple II, Atari 8-bit, C128 80 column.

## Speed

- [ ] Performance measurements and the remaining steps of the [improvement manual](improvement-manual.md).
- Paused by the owner: the Open Watcom NEC V20 code generator (the notes are in the local file NEC_V20.md).

## Real hardware (needs the owner's equipment)

- [!] Floppy writing on physical drives ([floppy hardware](floppy-hardware.md)).
- [!] C64 Ultimate turbo, REU, cartridge and several SIDs ([checklist](hardware-checklist-c64u.md)).
- [!] Serial Agent delivery end to end ([deployment](serial-agent-deployment.md)).
- [!] Osborne 1 has never been booted; the retrogames.biz machines are untested.

## Documentation

- [ ] The RetroBASIC plan still says nothing is implemented.
- [ ] [Documentation review](documentation-review.md): seven verification gaps.
- [ ] Tidy the old feature port plan (`feature-port-plan.md`, local) and toolchain inventory (`toolchain-inventory.md`, local).

## RISC OS desktop applications (2026-12-27)

- [x] Tracker and Tune Deck with a playlist, in a Wimp window on the Archimedes and Risc PC (RPCEmu and ArcEm).
- [x] RetroLink agent window (see Serial link).
- [x] The Archimedes and Risc PC images in `output/` rebuilt from the current templates.
- [ ] Listen to the player's sound; try it on a 1 MB machine; drag a song to it.
- [ ] Sample playback (the player uses the built-in voice); repaint the title on RISC OS 3.
- [ ] `output/` has no images of the other Wimp window editions (games `+win`).

## Commodore dual screen, split screen and large tiles (2026-12-25)

- [x] C128D / C128DCR dual screen editions (spreadsheet, word processor, Flip Fields, Twenty-one Table, Depot Shift) with
  cartridge and 16 MB REU, run in VICE.
- [x] Split screen C library, template and editor for the C64 and C128, run in VICE.
- [x] Mars Conquest large tile edition for the C64 Ultimate, run in VICE (x64sc with REU).
- [!] Run all of these on real hardware (two monitors, REU, U64 turbo; VICE has no U64 turbo).
- [x] RetroBASIC statements for the split screen: the `c64gfx` C library (bitmap drawing and text panel), the
  `retro_graphics` mapping and `SCREEN`, `SPLIT`, `PSET`, `PRESET`, `LINE`, `CIRCLE`, `DRAWTEXT`, `POINT` on the C64,
  C64 Ultimate and C128 (40 columns), with a template; run in VICE (x64sc, x128). Not run on real hardware or a U64.
- [x] Use the DCR's 64 KB VDC memory (bitmap manual pages): the games of the C128DCR profile show 640 x 200 pages with
  a large heading and pictures (`@picture`, drawn in the Sprites editor), three cached in VDC memory; run in VICE x128
  with 64 KB and, for the text fallback, 16 KB. The applications keep text manuals (their manual is on the VIC). The
  Manual editor's bitmap preview is built but not clicked through. Not run on real hardware.
- [x] More games for the dual screen editions: Breakwater Ledger, Touchline Cup, Vector Arena, Pong Duel, Kiln Circuit
  and Lucky Reels, each with a manual and a picture (all six started in VICE x128; not played through).
- [ ] The real-time games flicker on the C64 and C128 (full redraw each step, also outside the dual screen editions).
- [ ] Dual screen editions of the other games: their variables do not fit below `$8500`.
- [x] Variety in the large Mars rock tiles: four open rock tiles (frames of the `rock` sprite), picked by map position;
  run in VICE x64sc with a 16 MB REU. The edge tiles still have one picture each.
- [x] Spreadsheet and word processor on the plain C128 in 80 columns (templates existed): run in VICE x128 and fixed
  there. The word processor redrew too slowly and saved files named `@0:NAME` that it could not open (also on the
  C64); the spreadsheet did not switch to 80 columns by itself. Save and open checked on a disk image. Its document
  now holds 2,600 characters. The start-up self-tests do not fit in the C128 builds. Not run on real hardware.
- [ ] More room for the C128 word processor document (2,600 characters; the dual screen edition has 6,000).

## DOS Panels (the MS-DOS window system)

- [x] LVGL widgets and DOS LVGL forms as programs; 1-bit display drivers (Hercules, CGA, EGA, VGA, 800 x 600, more),
  tested in DOSBox.
- [ ] Test the drivers in PCem (Genius, Wyse 700, Olivetti, T3100e and the SVGA cards are not run yet).
- [x] Name the window system Panels; colour: dithering on 1-bit, 16 colours on EGA/VGA, 256 on SVGA.
- [x] Windows 95 style by default with a dark blue background; colour settings for decorators and background.
- [x] File Manager, run-length encoded icons, graphical spreadsheet, RetroLink window.
- [x] 25 graphics games in windows, with a template (HCM on the 386 only).
- [ ] Lantern Reach, Thistle Raid and Ridgefall in windows (they need a window backend of their own).
- [ ] Load programs from disk, so that more than about six games can be installed.
- [ ] Colour surfaces for games and desktop applications in windows (still white on black).
- [x] Resize windows, mouse cursor shapes, mouse support in the menus, prompts and built-in programs.
- [ ] Keyboard way to move and resize a window.
- [ ] Custom palette editor in the IDE.
- [x] 2D acceleration on S3: moved windows are copied by the card.
- [ ] S3 fills; other chips (Voodoo and others). 3Dlabs: PCem has no such card to test.
- [x] 286 build; 386 protected mode with a FreeRTOS port of its own.
- [ ] Protected mode: Tracker and Tune Deck, VBE 2.0 linear framebuffer, higher resolutions.
- [ ] Sound recorded and checked in PCem; a third-party mouse driver (CuteMouse) checked with real movement.
- [x] Graphical Tracker and the Tune Deck player on the Control Panel's sound card (tested in DOSBox only).
- [ ] Tracker and Tune Deck on real hardware and PCem; SB16, GUS, WSS, MIDI and the other cards have not been run there.
- [ ] Keep module samples in Panels songs (they are replaced by synthesized instruments); smaller song patterns in
  memory, so the games suite can also play music.
- [x] Port Panels to the Amiga 500 and 1200, first stage ([design](amiga-panels.md)).

## Amiga Panels (MS-DOS Panels on the Amiga 500 and 1200)

- [x] Port the window system so an Amiga 500 or 1200 can boot straight into it (IDE platform Amiga Panels).
- [ ] Speed it up on an A500, and add the File Manager, games and applications.
- [ ] Drivers for all Amiga hardware, a Control Panel to configure them, and the same settings in the IDE so that there is
      a preconfigured, known-good setup.
- [x] The windowed Tracker and Tune Deck (template "Desktop with Tracker and Tune Deck").

## Last in the queue: coding standard for the C code the IDE shows

Start when the other work above is done.

- [ ] Adopt a practical C coding standard for the templates, examples and tutorials, and apply it to their code.
- [ ] Explain the standard in the manual, and why to use it.
- [ ] Apply good practice such as design patterns, and explain each pattern in the tutorial of the code that uses it.
- [ ] Test the games again after the conversion.
- [ ] Put an index at the top of the user manual for reading it on the web.

## Programming courses

- [x] Five [courses](courses/README.md): C from the beginning, RetroBASIC, FreeRTOS in depth, game design, and requirements to testing.

## Progress log

- 2026-12-25: list created. Six agent branches merged into main (not pushed).
- 2026-12-25: C128D/DCR dual screen editions, split screen library and editor, Mars large tile edition added.
- 2026-12-25: full core test run after merging main: 2855 tests, 2841 passed, 10 skipped, 4 failed. The failures are three Amiga word processor compile tests (the cold LVGL build runs past the test's two minute step limit) and the documentation link test in a worktree (the linked toolchain-inventory.md is not tracked).
