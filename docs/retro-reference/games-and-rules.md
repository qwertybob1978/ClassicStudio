# Games worth making

Ideas from the game collections, game sources, rule files, newsgroup posts and CP/M user group disks on the discs of
the time. Rules of play may be implemented; write all texts, art, levels and music ourselves. Read
[Names and rights](#names-and-rights) before choosing a title.

**Fits:** `T` = 8-bit text screen, `G` = 8-bit graphics, `16` = 16-bit. A `T` game also works on the larger machines.
Turn games suit two machines on a serial cable.

## Board games

- **Hex** (T G 16). Players place stones on a rhombus of hexagons. Each must link their own two opposite sides. There
  are no draws and the first player has the advantage, so let the second player swap sides after the first move.
  *Opponent:* count the stones each side still needs for a link (a shortest path search); two empty cells that both
  join the same stones count as connected. *Data:* board size.
- **Game of Y** (T G 16). One joined group must touch all three sides of a triangular board; corners belong to both
  sides. No draws. A board with a few points that have only five neighbours weakens the first player. *Opponent:* as
  Hex. *Data:* a neighbour list per point, so new board shapes need no code.
- **Loop and line tiles** (G 16; T with line characters). One kind of square tile, two faces, each with a black and a
  white track. Place a tile so colours match. A gap entered by two tracks of one colour is filled at once by force; a
  gap with three makes the move illegal. Win with a closed loop of your colour, or a path across at least 8 rows or
  columns. This is Trax, a commercial game. *Opponent:* search, with threats to close a loop scored high.
  *Data:* six tile orientations and a sparse board that grows.
- **Reversi** (T G 16). Place a disc so that it traps a straight row of enemy discs, which turn over. Most discs wins.
  *Opponent:* value corners high and squares next to an empty corner low, prefer to keep many moves open, and search
  to the end in the last moves. *Data:* a table of square values.
- **Four in a row, five in a row** (T G 16). Drop or place stones until a line is made; a 3D grid is a variant.
  *Opponent:* alpha-beta; score every possible winning line that is still open by how many stones it holds. Board
  size and line length can be settings. The plain forms are solved (the first player can force a win), so a perfect
  opening book is no fun to play against.
- **Mancala** (T G 16). Six pits per side and a store each, 3 to 6 seeds per pit. Take one pit and drop its seeds one
  by one counter-clockwise, into your own store but not the other. End in your store: move again. End in an empty pit
  of yours: take the seeds opposite. When one side is empty, the owner of the rest takes them; most seeds wins.
  *Opponent:* alpha-beta on the store difference; search depth is the level. Variants where sowing continues from the
  last pit can let the first player win before the other moves: test a variant by computer before using it.
- **Amazons** (G 16; T). On 10 x 10 each side has four pieces. A turn moves one like a chess queen, then shoots from
  there, also along a queen line, to block a square for good. The last player able to do both wins. *Opponent:* count
  the squares each side can reach first. Many moves per turn, so search shallow. Invented by Walter Zamkauskas.
- **Disperse your pieces** (T G). 5 x 5 board, seven pieces each. A piece may move (any distance in a straight line
  over empty squares) only if it touches one of its own colour. A piece that touches nothing at all must be fixed on
  your next turn, or you pass. Win when each of your pieces touches only enemy pieces. Rules published in 1994 by
  Augustine Carreno as "Entropy", all rights reserved: ask, or change the game.
- **Go on small boards** (any). Surround territory; capture groups without free neighbours. *Opponent:* strong play is
  far beyond small machines. On 9 x 9, use capture, escape and shape rules with a little search.
- **Chess and variants** (T G 16). *Opponent:* alpha-beta, a material and position score, and an opening book in an
  editable file. Variant ideas: pieces that capture by jumping to the square beyond; four players in two pairs where
  one move must be made on two boards.
- **Backgammon** (T G 16). Move by two dice towards home, hit single pieces, then bear off. *Opponent:* list all legal
  plays of the roll and score each resulting position; deep search costs too much. Keep a table of how many of the 36
  rolls hit a lone piece 1 to 12 points away: 11, 12, 14, 15, 15, 17, 6, 6, 5, 3, 2, 3 (nothing in the way).
  Levels: different score weights.

## Card, dice and word games

- **Five dice score sheet** (T G 16). Up to three throws per turn, keeping any dice, then fill one empty row of a
  score sheet. *Opponent:* for each row take the score minus a "par" for that row and choose the best; reroll the
  dice that do not help. Several human and computer players fit easily. Make our own sheet and name.
- **Ask for a rank** (T G). Ask the other player for all cards of a rank you hold, else draw; four of a kind scores.
  *Opponent:* ask for what the human asked for, otherwise what it has not asked for longest. Offer a weak and a strong
  level.
- **Guess the word** (any). Guess letters before the misses run out. *Data:* a text file of words or phrases, one per
  line, so each language is a new file.
- **Crossword tiles** (T G 16). Build crossing words from letter tiles with bonus squares. *Opponent:* try rack letters
  at each anchor square against a compressed word list. The word list is the limit on 8-bit machines, and its licence
  must allow our use.

## Hunting, mazes and chasing

- **Cave hunt, "Wumpus"** (T). 20 rooms, 3 tunnels each, one monster, pits, bats that carry you elsewhere. Warnings
  come from neighbouring rooms. An arrow flies through up to 5 rooms that you name, goes astray where no tunnel
  exists, and can hit you. 5 arrows. A shot can wake the monster and move it. *Data:* the room graph.
- **First person maze** (T G 16). A small grid (15 x 10 is enough), a few chasing robots, limited shots, and boxes
  that hold a compass or a distance finder. On text screens draw each robot and box as character pictures in four
  sizes, one per distance. *Data:* generated maze (see [Game techniques](game-techniques.md)).
- **Chasing robots** (T G). Every robot steps towards you after your move. Two that collide leave a wreck, which
  kills others and can be pushed. You may jump to a random place or use a few bombs. A real-time version and faster
  robot types add levels. No opponent logic is needed.
- **Maze treasure** (T G 16). Collect treasure, shoot or avoid the chasers. Many hits are allowed and a first aid
  post appears every few mazes. *Data:* maze files with object places; chaser speed and number per level. The chaser
  takes the open turn that shortens the distance, with some random moves.
- **Dot maze** (T G 16). Eat everything while four chasers hunt; a power item lets you hunt them for a short time.
  Give each chaser a different rule. Use our own characters and maze.
- **Mine field** (T G 16). Open squares; a number tells how many neighbours hide a mine; mark the mines. An empty
  square opens its neighbours too. Place mines after the first click.

## Action games

- **Artillery with gravity** (G 16; T as a coarse plot). Two players give angle and speed in turn. Variants: wind, or
  planets of different density that pull the shot, and a rare black hole. *Opponent:* remember the last miss and
  adjust. *Data:* a setup editor to place ships and planets.
- **Tank duel** (G 16). Two or three tanks on one keyboard or cable. Scenery can be shot for points that only count
  when you also hit a tank.
- **Light trails** (T G). Each player leaves a wall behind; whoever hits one loses the round. *Opponent:* choose the
  direction with the most free space (a flood fill). Settings: rounds to win, speed, obstacles.
- **Ship against submarines** (T G). A ship moves along the surface and drops a limited number of charges on
  submarines at several depths; deeper targets pay more.
- **Catch the falling things** (G). Catch the good ones, avoid the bad ones; missing two good ones in a row costs a
  life. Very small, good as a first game or sample.
- **Sideways shooter** (T G 16). A ship that accelerates and turns in a scrolling sector with mines, fighters and
  larger ships of different behaviour. The ground can be computed instead of stored.
- **Scrolling road** (T G). Steer on a track that scrolls down, with speed control, forks and short cuts. *Data:* a
  text script of track pieces with repeat counts and signs, which is easy to edit.
- **Shoot the matching digit** (T). Digits creep in from one side; set your digit and fire when it matches one. A wrong
  shot costs points. Fits one text line.
- **Steer the ball by walls** (T G). A ball bounces on its own; you add or remove wall pieces where it is, to steer it
  into a target. Score is the time for 20 targets.
- **Ship exploration** (G 16). Screen by screen through a space ship: keys, a few objects to bring back, limited life
  support and two weapons fed from power packs that you carry. *Data:* a room map editor and a tile editor.
- **Climbing obstacle course** (G). One screen per level of walls, gaps, swinging ropes and missiles; cross to reach
  the goal. *Data:* an obstacle list per screen.
- **Falling rocks cave** (G 16). Dig through earth, collect gems, rocks fall when undermined, find the exit in time.
  *Data:* one character per cell; levels are tiny.
- **Also common:** bat and ball, wall breaker, and rock shooter. Good library samples; the best known names are
  trademarks.

## Adventure and role play

- **Text adventure** (T). Rooms, objects and short commands; data, not code. Layouts seen:
  - a word list where synonyms share a number, then per room a table of (verb, destination, condition), and texts by
    number;
  - one line per room: exits as direction letter and room number pairs, then the description;
  - wanderers: a character with a list of rooms where it may turn up.

  Keep the text on disk and load it when needed; add save and restore from the start. Design hints: hide things under
  or inside others; give a clue for every special tool; use one-way exits and twisting mazes sparingly; never let a
  player become stuck for good without knowing; offer more than one solution to some problems. A build tool can
  check that every room is reachable.
- **Shared adventure** (T). Several players in one world over serial links or a network: talk, fight, hand over
  items, score points by bringing treasure to a drop place.
- **Roguelike** (T; tiles on G 16). Generated dungeon levels, one hero who grows, monsters, unidentified items,
  permanent death. *Data:* monster and item tables. Magic can be built from a few effects (fire, light, force)
  and operators (area, delay, repeat) with a cost, so spells combine without new code.
- **Tile adventure** (G 16). Top-down world in three layers: ground, see-through overlays (trees, tables, edges
  between ground types) and objects or people. Keep "can walk here" and other flags in a table per tile.

## Strategy

- **Hex grid war game** (G 16; T). Terrain, unit strengths, turns. *Data:* map and unit editors. *Opponent:* a
  commander gives goals to groups, groups order units, and reports come back up.
- **Empire building** (T G 16). Each map sector gets a job (food, ore, factory, fort); goods move between sectors; a
  technology level unlocks ships, aircraft and artillery. Turns can go by serial cable or saved file.
- **Robot duel with loadouts** (T G 16). Armour on several sides, weapons with a best range, weight that costs speed.
  A good computer unit needs no AI theory: keep the best range for its weapon, end a move with strong armour to the
  enemy, run when badly damaged, and use only what a human could see. Improve it by watching games.

## Toys

- **Cell life** (T G). Conway's rules on a wrapping field, with an editor, stamps to save and load patterns, rotate and
  mirror. A good test of a fast cell update routine.

## Names and rights

Rules and ideas can in general be implemented; names, texts, art, levels, music and code are protected. This is not
legal advice: search the trademark registers before release.

| Do not use as a title or copy | Use instead |
|---|---|
| Othello | reversi |
| Yahtzee | our own dice name and score sheet |
| Scrabble (also its board layout) | our own word game and layout |
| Connect Four, Qubic | four in a row, 3D noughts and crosses |
| Trax (rules text copyrighted by its inventor) | our own name; consider asking the inventor |
| Entropy by Carreno (rules text copyrighted) | ask the author, or a changed game with our own name |
| Tetris (the look of the game is also defended) | avoid falling four-square block games |
| Pac-Man, Breakout, Pong, Asteroids | maze chase, wall breaker, bat and ball, rock shooter |
| Boulder Dash, Tron, Defender, Hunchback, Tutankham | own names, heroes and levels |
| Enterprise, Klingon, Twilight Zone, Casio | own setting and names |
| Game of Life (also a commercial board game) | cell life |

Also:

- Hex (Piet Hein), Amazons, Game of Y and Empire have been sold or published under those names: check first, and
  credit the inventor.
- The CP/M card and board games and adventures are ports with their own authors. A statement such as "public domain"
  covers only the files it was written for. GNU Chess is under the GPL: do not copy it into our libraries.
- Conversions of arcade or home computer games remain copies of them, even when the converter calls them public
  domain.

The CP/M User Group disks show how much fits in a small text machine: adventures, card, dice and board games with
computer players, a maze in perspective, shooters and tools, in small C compilers.
