# Ford and Ridge

Take the river crossing as the Vale Company, or hold it for eight rounds as the Crossing Guard. The three
scenarios are Willow Ford, Lantern Bridge, and Slate Narrows. You can play either side against the computer or
take turns with a second person at the same machine.

![Willow Ford in the PAL C64 graphics edition](../../../../images/overview/ford-and-ridge-c64.png)

[PAL C64 downloads](../../../../../output/c64/ford-and-ridge/README.md)

## Play on PAL Commodore 64

1. In New Project, select **Commodore 64 > C64 PAL > Game**, then choose **Ford and Ridge (graphics)** or
   **Ford and Ridge (text)**. Choose **Build & Run**.
2. Press **1–3** to choose a scenario and **M** to choose your side or a local two-player match. Press **Space**
   to start. The Vale Company acts first each round.
3. Use **A/D** for west and east, **W/E** for northwest and northeast, and **Z/C** for southwest and southeast.
   Press **Space** on one of your counters to select it. Press **Space** on an empty hex to move or on an enemy
   counter to attack. Press **N** to end your turn and **Q** to quit.
4. On the result screen, press **Space** to return to the scenarios. Play a different crossing or retry the same one.

For two machines, choose the **Ford and Ridge, two machines** text edition. The Company player presses **H** to host
and the Guard player presses **J** to join. The host chooses the scenario. Press **S** for local play.
[Serial setup](../../../../serial-link.md)

The Company wins by occupying the marked crossing when the Guard ends a turn. The Guard wins if it keeps the
Company off the crossing through eight rounds. Destroying the opposing force also wins immediately.

## Read the board

The marked crossing is the objective. Unit letters are **S** for scouts, **I** for rifles and **E** for sappers.
The graphics edition colours Company and Guard counters differently and highlights the selected hex. The text
edition uses **+** and **−** markers for the two sides, and an asterisk for the selected counter. The top line
shows the round, and the next line gives the counter under the cursor and its remaining strength.

Each unit can move once and attack once per turn. Attacking uses up its move, so move before attacking. Entering
a zone of control next to a hostile counter ends the move. Woods and ridges give cover and block shots through
their hexes. The river can be crossed at the marked ford or bridge.

## Edit a scenario

Open the Map editor, select one of the three `.cmhex` files in `assets/data`, and increase the movement cost of
woods for the Light unit class. Save and build again. Try the same scout move into the woods before and after the
edit. You can change attack range and sight blockers in `ford.cmdata` with the Data editor, or change the graphics
board's `ford_hex.cmsprites` in Sprites. All editions use the same exported maps and rules.

The C engine walks the six neighbours of each pointy-top hex and finds affordable routes in order of movement
cost. Combat uses a straight hex line, and the computer compares terrain routes, cover, and targets. Open the
Tests pane for scripts that take the crossing, hold through the time limit, and quit.
[Specification](../../../../game-specs/ford-and-ridge.md)

## Edition record

| Platform and profile | Edition | Language | Build | Start | Speed | Art | Sound | Picture |
|---|---|---|---|---|---|---|---|---|
| PAL C64 | Graphics, local and computer play | C | yes | yes, VICE 3.10, 2026-12-28 | 1.48 s to draw Willow Ford. The first three computer actions took 0.90–1.40 s each, including redraw. | VIC-II hires hex tiles | silent | current |
| PAL C64 | Text, local and computer play | C | yes | yes, VICE 3.10, 2026-12-28 | gameplay timing open | staggered character board | silent | current |
| PAL C64 | Text, serial play | C | yes | yes, paired VICE 3.10, 2026-12-28 | gameplay timing open | staggered character board | silent | current |
| Additional platforms and editions | Feasibility in specification | C, C++, RetroBASIC | not tried | not tried | open | open | open | open |

Two VICE instances agreed on the winner and state checksum after a linked match. A human playthrough and
testing with a physical serial link remain open.
