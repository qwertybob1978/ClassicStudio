# Definition of done for a full game

A full game in ClassicStudio is more than a program that compiles. It is a **learning example of one archetype**
(maze chase, block pushing, shoot 'em up and so on): a reader picks it in the New Project wizard, runs it on their
machine, reads how it works, changes it in the editors, and tests their change.

This page says when such a game is finished. It is written for anyone who adds or changes a game, people and AI tools
alike. It adds to the repository rules in `AGENTS.md`; it does not replace them.

## The short version

A game is done when a learner can, on **every platform it is offered for**:

1. **find** it in the wizard, with a picture,
2. **build** it without extra steps,
3. **play** it from start to every ending, at a speed that is fun,
4. **read** how to play it and how it is built,
5. **change** it in the editors without touching generated files,
6. **prove** with tests that it still works.

## Words used here

| Word | Meaning |
|---|---|
| Archetype | A kind of game with its own central problem, for example real-time pathfinding in a maze chase |
| Edition | One form of the same game: a language, a screen mode, one or two players |
| Offered | The wizard shows the edition for that platform and hardware profile |
| Evidence | Something another person can repeat or look at: a test name, a command, a picture of our own output |

## 1. The design

- [ ] The game is original: its own name, characters, art, levels and music. Nothing is copied from another game.
- [ ] The archetype and its main lesson are written down in one sentence.
- [ ] A large game has a specification in [game-specs](game-specs/) before the code is written.
- [ ] The rules are complete: goal, controls, scoring, lives or turns, every ending, restart and quit.
- [ ] The levels are fair and can be finished. There is no unreachable item, no trap without a way out, and no
      opponent that can never reach the player or can never be avoided. A test checks what can be checked.
- [ ] Difficulty rises across levels, and a game of chance has a stated return that a test verifies.

## 2. Platforms

The starting position is **every platform the IDE supports**. A platform is left out only for a reason that is
written in the game manual, for example "the code does not fit in 128 KB" or "the board is wider than this screen".
"Nobody tried" is not a reason: such a platform is open work, not an exclusion.

For each platform and hardware profile that offers the game:

- [ ] **It starts.** The program from the wizard has been run in the emulator (or on the real machine) and reached the
      title or the first frame. A successful build proves nothing about this.
- [ ] **It fits.** The program, its data, buffers and stack stay below the limits of the machine, with room left for a
      learner to add something. State how much is free.
- [ ] **It plays well.** Input reacts at once and the game runs at a speed that is fun. As a guide: a real-time game
      updates at least 10 times a second, a turn-based game redraws within 1 second. A slower edition is not offered,
      or the manual says plainly that it is slow and why.
- [ ] **It looks right.** It uses the machine's own graphics mode and fills the screen as intended. 1-bit screens
      (Hercules, compact Macintosh) have their own hand-made art at native resolution, never a scaled or dithered copy
      of colour art.
- [ ] **It sounds right.** Music and effects work, can be muted, and never stop the game. A silent edition says why.
- [ ] **Controls fit the machine.** Keyboard always; joystick, pad or mouse where the machine normally has one. The
      screen shows the keys or buttons that are really there.

## 3. Editions

Offer each edition below wherever the machine can support it.

| Edition | Done means | Applies to |
|---|---|---|
| Full screen, graphics | The reference edition: native mode, complete rules | Every platform with a graphics layer |
| Text | Complete rules with characters only | Turn-based games, and machines without graphics |
| Windowed | The same game in a window, with menus, redraw after being covered, and a clean close | Machines with a windowing system (GEM, the RISC OS desktop, Macintosh, Panels on MS-DOS and Amiga) |
| High resolution | Art redrawn for the larger screen, not upscaled | Profiles with a higher native resolution |
| Two players over a serial link | Both machines stay in step; a lost link ends cleanly | Games where two players make sense, on machines with a serial port |
| Dual screen | The second screen carries useful information | Commodore 128 and other two-display setups |

All editions share one set of rules. Only drawing, input and sound differ.

## 4. Programming languages

| Language | Done means | Applies to |
|---|---|---|
| C | The reference implementation. Readable, commented where the reason is not obvious, and following the C coding standard (`docs/coding-standard.md`) | Every offered platform |
| C++ | The same game with the same behaviour, designed as C++ (classes with one job each), following the C++ standard (`docs/cpp-coding-standard.md`) | Platforms with a free C++ compiler |
| RetroBASIC | The same rules, short enough to read in one sitting | Where the compiled BASIC is fast enough and the machine is a BASIC target |

- [ ] Anything a BASIC edition needs that the libraries lack is written in C first, as a library with a header,
      documentation and tests. The BASIC statement only maps onto it.
- [ ] The editions agree: the same levels, the same scores, the same endings. Where they cannot, the manual says so.

## 5. Editable content

- [ ] Levels, maps, tiles, sprites, palettes, rules, statistics, text, music and key bindings are asset files under
      `assets/`, and the build exports them to headers. No content is typed into the engine.
- [ ] Every asset opens in a WYSIWYG editor. If no editor fits, one is added with the game
      (see `docs/editor-specs.md`).
- [ ] The IDE shows only the editors that apply to this game and platform, with a test for it.
- [ ] A learner can make a visible change (a new level, a new sprite), build, and see it, on every offered platform.
- [ ] Original 1-bit and high-resolution art is editable too, not only the colour art.

## 6. Wizard and IDE

- [ ] New Project offers the game under the right platform, hardware and category, with a one or two sentence
      description and a preview picture of **the current game on that kind of machine**.
- [ ] The new project uses the standard workspace (`src/`, `assets/<kind>/`, `docs/`, `build/`), and builds and runs
      with the standard commands, with no file edited by hand.
- [ ] A missing tool produces a message that says which tool and how to install it.
- [ ] Code completion, navigation and the built-in help work for the game's sources.

## 7. Tests

- [ ] **Rules tests** run the engine on the development PC, without an emulator.
- [ ] **One test script for every ending**, available in the Tests pane.
- [ ] **Content tests** check what a level or table must always satisfy, such as "every dot can be reached".
- [ ] **Build test:** every offered combination of platform, profile, edition and language builds.
- [ ] **Start test:** every offered combination has been started in an emulator. Automate it where the emulator can
      run unattended; otherwise record the date, the emulator and the result.
- [ ] **Size test:** the machines with a tight memory limit check the linker's map, so that growth fails a test and
      not a player.
- [ ] A change to shared code (graphics layer, sound, engine) re-runs these for every game that uses it.

## 8. Documentation

- [ ] A **game manual** under `docs/games/types/`: how to play, controls per machine, scoring, endings, what differs per
      platform, and why a platform is left out.
- [ ] A **how it is built** section: the structure, the one idea the archetype teaches, the memory and speed choices,
      and the files a learner edits.
- [ ] At least one exercise: "change this, and see that".
- [ ] The README, the user manual and the developer manual are updated as `AGENTS.md` requires.
- [ ] Pictures show our own output only and are **current**. A change to art, levels or layout retakes them.
- [ ] A course chapter that uses the game still describes it correctly.

## 9. Downloads

- [ ] `output/<platform>/<game>/` holds the disk, cartridge or tape image made from the current sources, with a
      thumbnail and a README saying how to run it.
- [ ] The image has been started, not only built.
- [ ] No ROMs, system files or other material of the machine's maker are included.

## The record to keep

Each game manual ends with a table like this. It is the honest answer to "is it done?".

| Platform and profile | Edition | Language | Builds | Starts | Speed | Art | Sound | Picture | Notes |
|---|---|---|---|---|---|---|---|---|---|
| Commodore 64 PAL | Graphics | C | yes | yes, emulator name and date | updates per second | native | yes | current | |

Use `yes`, `no`, `not offered (reason)` or `not tried`. Never write `yes` for something that was only built.

A game is **complete** when no row says `no` or `not tried`. Until then it can be published as long as the manual
shows which rows are open and the wizard does not offer an edition that does not work.
