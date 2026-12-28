# Ford and Ridge

Ford and Ridge is a hex wargame about reaching a river crossing with enough movement and cover to take and hold it. Three scenarios put the same companies on different approaches to the river.

## Rules

The Crossing Guard defends the marked ford or bridge. The Vale Company moves first in each round. At the end of the Guard turn, the Company wins if one of its counters occupies the crossing. The Guard wins if it prevents that for eight rounds. Destroying the opposing company ends the scenario immediately. Each scenario is playable on its own or in order. Either side can be controlled by the computer in solo play. Two people can share one machine.

Each counter may move and attack once per turn. Attacking consumes any remaining move. Movement uses the cheapest legal route up to the unit's allowance. Entering an enemy zone of control ends that move. Friendly counters block the route and only one counter fits on a hex. The reference rules begin with the full roster on the board. Rivers are impassable except at ford and bridge hexes. Terrain and units are editable.

Combat is deterministic. A target takes its attacker's strength rating minus half the sum of its own defence rating and the terrain bonus in quarter steps, with a minimum of one point of damage. The attacker's current hit points do not change its rating. Attacks require range and a clear hex line. Woods and ridges in intervening hexes block shots. Standing in one of those hexes gives cover and does not obstruct your own shot. The opponent weighs route cost, distance to the crossing, cover, and legal targets. It processes one counter at a time.

## Scenarios and assets

| Map | Situation |
|---|---|
| Willow Ford | A central crossing and a broad, mostly clear approach |
| Lantern Bridge | A southern bridge reached through a belt of woods |
| Slate Narrows | A northern ford, close ridges and a defended approach |

Use the Map editor for terrain, the pointy-top hex grid, costs, unit statistics, deployment and the objective.
Each map exports through the shared `.cmhex` exporter. Use Data for range, sight blockers, drawing colours,
interface text and keyboard bindings. The graphics edition stamps tiles exported from the editable hex outline
and draws counters with the portable font. The text edition displays the same board as staggered rows.

## Target editions

| Platform | Feasibility |
|---|---|
| PAL C64 | Reference text and full-screen graphics, plus a two-machine text edition, sharing the C engine |
| C64 Ultimate, other C64 profiles, C128, Apple II, Atari 8-bit, ZX Spectrum, MSX and Amstrad CPC | Reduced graphics or text candidates. Time the turn loop on stock hardware. |
| Commodore VIC-20, PET, Plus/4 and C16, Oric, BBC Micro, TRS-80, Exidy Sorcerer, Osborne 1 and CP/M | Text candidates. Check column width and unexpanded memory before offering any edition. |
| Macintosh, MS-DOS, DOS Desktop, Amiga, Amiga Panels, Atari ST, Archimedes and Risc PC | Full graphics and text candidates, including windowed editions. Compact Macintosh and Hercules require native 1-bit art and screen layouts. |
| NES, Master System, Game Gear, Mega Drive, Atari Lynx, Game Boy and Game Boy Color | Reduced graphics candidates. Check tile budget, pad controls and viewport width. |

The PAL C64 text link uses the shared serial backend. Additional languages require matching outcomes with the
C rules. The record in the manual lists the offered and verified editions.
