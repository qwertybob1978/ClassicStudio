# Crater Duel

Compete for the Copper Cup with two to four crews. Take one shot per turn, tear holes in the ridge and buy shells
with the credits you earn for damaging rivals. The default match has three rounds.

![The surveyed ridge in Crater Duel on a PAL Commodore 64](../../../../images/overview/crater-duel-c64.png)

## Play on PAL Commodore 64

1. Create **Crater Duel (graphics)** under **Commodore 64 > C64 PAL > Game**, then choose **Build & Run**.
2. Choose **2**, **3** or **4** crews. Press **X** to select a crew and **C** to toggle computer control. **G**
   switches between Surveyed Ridge and Seeded Hills. Start with **Space**.
3. Aim left or right with **A/D** or the horizontal cursor keys. Raise or lower the barrel with **W/S** or
   the vertical cursor keys. Use **+** and **âˆ’** to change power. The top of the screen shows wind and armour.
4. Switch between your free and purchased shell with **X**, then fire with **Space**. You can also use the joystick
   for aim and fire. **M** mutes effects. **Q** leaves the game.
5. Between rounds, browse the shop with **X**, buy with **Space**, or pass with **P**. You can carry one purchased
   shell. When the cup results appear, press **R** to return to crew setup or **Q** to exit.

The last tank standing wins the round. If the turn limit expires, the living tank with the most armour wins. Equal
armour at the limit or destruction of every tank draws the round. The cup goes to the crew with the most round wins.
If the leading crews tie, the cup is drawn. Tanks start each round with restored armour.

## Edit the game

Open `assets/levels/crater.cmlevel` in Level to raise or lower the surveyed ridge. Build a solid column all the way
to the bottom. Keep the four spawn objects on the first clear cell above the ground. Save, rebuild and choose
**Surveyed Ridge** to see your change. A ridge in front of a crew makes a low shot harder to land.

Use the Sprites editor for `crater.cmsprites` and the Data editor for `crater.cmdata`. As an exercise, raise the price
of the Kiln shell, play the first round, then see how much damage you need to earn the difference. Select **Tests >
Generate all > Run all** to check the original win, draw and quit scripts. Changing the rules or bindings may require
changes to those scripts.

The C engine uses fixed-point coordinates for flight and keeps one byte of ground height per column. An impact updates
the affected heights and tanks. The C64 draws changed spans and uses hardware sprites for tanks and the shell. The
reference edition plays SID effects. [Game specification](../../../../game-specs/crater-duel.md)

Computer turns take longer than local input turns. In VICE on PAL C64, nine computer aim calculations took
1.6 to 3.7 emulated seconds each. The timing runs from entry to the aiming routine to the next shot.

## Edition record

| Platform and profile | Edition | Language | Builds | Starts | Speed | Art | Sound | Picture | Notes |
|---|---|---|---|---|---|---|---|---|---|
| PAL C64, `c64-pal` | Full-screen graphics, local and computer crews | C | yes | yes, VICE 3.10, 2026-12-28 | 49.56 startup frames/s, 1.6–3.7 s for computer aim | C64 hires bitmap and sprites | SID effects | Current playfield | 2,327 bytes below sprite RAM. Human playthrough and interactive redraw timing open. |
| Other hardware profiles and platforms | Graphics, windowed, serial and language editions as applicable | C, C++, RetroBASIC | not tried | not tried | not tried | open | open | open | Feasibility in the specification |

[Download and run on PAL C64](../../../../../output/c64/crater-duel/README.md)
