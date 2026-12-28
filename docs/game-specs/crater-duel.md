# Crater Duel specification

Crater Duel is a turn-based artillery game about fixed-point motion, changing collision geometry, and correcting a shot from its landing point. Crews compete for the Copper Cup on surveyed ridges and seeded landscapes.

## Rules

Two to four local crews can be human or computer-controlled. The solo setup has one human and a computer crew. Two machines can play a two-crew match once the serial edition is available. The first release holds tanks in place between shots. Walking and jumping crews are a later edition.

Each match has three rounds, with a different wind and terrain seed in each round. Each crew aims left or right, selects an elevation and power, and fires one shot per turn. The ground falls away where a shell explodes and tanks settle onto the new surface. Crews earn credits for damage to rivals. Between rounds, each crew can buy a shell for one shot in the next round or keep their credits. Base shells are always available. New rounds restore armour and rotate the starting crew.

The last tank standing wins the round. If all tanks are destroyed, the round is drawn. If the turn limit expires, the living tank with the most armour wins and a tie draws the round. After the last round, the most round wins takes the cup. A tie draws the match. The ending shows each crew's round wins and credits, with options to restart or quit.

| Action | Default key |
|---|---|
| Aim left or right | A/D or Left/Right |
| Change elevation | W/S or Up/Down |
| Change power | +, − |
| Select shell or shop item | X |
| Fire or confirm | Space |
| Mute | M |
| Leave match | Q |

Wind acts horizontally throughout flight. Gravity acts vertically. The simulation uses fictional game coordinates and units. A deterministic seed controls wind and optional generated hills, so a replay needs only the asset revision, seed, crew setup and turn inputs. The computer adjusts its next attempt for the same target using the range error from the last shot. Computer turns have a bounded number of trial trajectories. A serial edition will exchange turn actions and compare the resulting state at each turn boundary using the shared link.

## Editable content

| Asset | Editor | Content |
|---|---|---|
| Surveyed ridge | Level | The side-view height profile and starting positions in the PAL C64 reference |
| Rules, crews, generator and shell tables | Data | Round and turn limits, gravity, wind limit, seeded hills, damage, radius, credits, shell price and names |
| Sprites | Sprites | Tanks, shell and impact art. Dedicated Macintosh and Hercules sets are planned. |
| Display and controls | Data | Display colours, HUD messages, key bindings |
| Effects | Data | SID cues in the PAL C64 reference. Music and ending jingles remain open. |

A build exports these assets to C headers. The match engine accepts landscape and rule data from the caller. The game board is one height byte per column in the reduced renderer. A native high-resolution renderer can use a wider height field and its own HUD layout. A larger bitmap implementation can follow if it fits and supports useful overhangs.

## Platform feasibility

These are intended editions. Availability requires a successful build, a first frame, and the play and artwork checks in the definition of done.

| Platform | Intended edition | Constraints to verify |
|---|---|---|
| Macintosh | Full graphics, full screen and separate windowed colour edition | Dedicated 512 × 342 art for compact 1-bit machines. Colour window redraw and close. |
| MS-DOS | Full VGA and Hercules, reduced CGA/EGA, Panels window where viable | Dedicated 720 × 348 Hercules art. Dirty terrain ranges on 8088. |
| DOS desktop | Full windowed game | Panels input, expose and close. |
| Amiga, Amiga Panels | Full graphics, Workbench and Panels windows | Chip RAM budget and window redraw. |
| C64, C64 Ultimate, C128 | Reduced graphics, full rules | One height per column, redraw affected cells. Verify C128 dual screen and REU editions separately. |
| Apple II | Reduced graphics | Hi-Res only. Time crater redraw and use native speaker effects. |
| Atari 8-bit, ZX Spectrum, MSX, Amstrad CPC | Reduced graphics | Tile or attribute-aligned terrain redraw; verify worst-case projectile step and shop display. |
| Atari ST, Archimedes, Risc PC | Full graphics, including desktop editions | Native redraw, joystick where available, serial handoff. |
| NES, Master System, Game Gear, Game Boy and Game Boy Color | Reduced graphics | Bound the changed tiles per vblank. Use pad controls and a camera on narrow screens. |
| Lynx, Mega Drive | Reduced Lynx and full Mega Drive graphics | Check Lynx RAM and redraw time. |
| VIC-20, Plus/4 and C16, Oric, BBC Micro | Reduced graphics candidate | Requires terrain and HUD renderer beyond the existing text-oriented game backends. Check unexpanded RAM separately. |
| PET, TRS-80 Model 4/4P, Exidy Sorcerer, Osborne 1, CP/M | No text edition | The game requires a visible trajectory and changing terrain. Graphical or block graphics editions remain open where a profile can render both. |

The C reference edition comes first. On platforms with a C++ toolchain the C++ edition should reproduce the same match outcomes. RetroBASIC needs to call the C rules and use the same data. The serial edition is qualified separately on hardware with serial support.

## Acceptance

Host tests cover known trajectories in calm and windy conditions, impact between columns, ground settling, self-hits, misses, round timeout, tied and winning matches, and valid and invalid purchases. Content checks prove that each terrain contains distinct, in-bounds spawn sites with room above the ground. A human plays the reference match from setup to the cup, restarts it, and tries the other ending scripts. Each offered edition is built and started before its wizard entry and download are published.
