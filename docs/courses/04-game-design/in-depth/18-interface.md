# In depth: screens and interface

[Back to chapter 18](../18-interface.md) | [Course index](../README.md)

Welcome. A clear screen lets your player think about the game instead of the display. Here you will find names for the
parts of an interface, contrast figures and a short review list. Nothing here is required, but your players will feel it
if you use some.

## Where interface information can live

Erik Fagerholt and Magnus Lorentzon (in a 2009 thesis at Chalmers, *Beyond the HUD*) sort interface elements by two
questions, which you can ask of anything you put on screen: is it part of the game's story world, and is it drawn in the
game's space?

| | Drawn in the game space | Drawn flat on the screen |
|---|---|---|
| Part of the story world | **diegetic**: a gauge in the cockpit | meta: rain on the "lens" |
| Not part of the story world | spatial: a marker over a unit | non-diegetic: a score line |

Lantern Reach's compass strip sits in an instrument panel (diegetic in spirit); Mars Conquest's health in the status line
is plainly non-diegetic. Neither is better. Diegetic elements help the fantasy; flat ones are easier to read.

## Visual hierarchy

The eye goes first to what differs in size, brightness, movement and isolation. You only have so much of each, so spend
them in order of importance.

| Priority | Examples | Treatment |
|---|---|---|
| must react now | ghost near, fuel nearly empty | movement, blink, sound |
| needed for the next decision | cargo price, cards, lives | near the action, large |
| background | total score, level name | edge of the screen |

Things that belong together should sit together and apart from others; this is the *proximity* principle of Gestalt
psychology.

## Contrast and colour

The Web Content Accessibility Guidelines ask for a contrast ratio of at least **4.5 to 1** for normal text. The ratio is
`(L1 + 0.05) / (L2 + 0.05)`, where L1 and L2 are the relative luminances of the lighter and darker colour. White on black
is 21 to 1. Blue on black is very low, and blue text was a common mistake on home computers.

Please do check colour, because some of your players will not see it as you do. Colour vision deficiency is common:
about 8 in 100 men of Northern European descent, and far fewer women. The usual form confuses reds with greens. Test a
screenshot in grey: if two things become the same, add shape, pattern or position. A 1-bit edition is this test carried
out for you.

## Text on old screens

- A character cell of 8 x 8 pixels gives 40 columns on a 320-pixel screen.
- Composite video smears colour: thin coloured text on a coloured ground becomes unreadable on a television, though an
  emulator's sharp picture hides it.
- PC CGA's 640 x 200 mode and the Hercules screen have pixels that are not square; a circle in one edition is an oval in
  another unless drawn for it.

## Screen flow

```mermaid
stateDiagram-v2
    [*] --> Title
    Title --> Help: ask for help
    Help --> Title: back
    Title --> Play: start
    Play --> Pause: pause
    Pause --> Play: resume
    Pause --> Title: quit
    Play --> Result: won or lost
    Result --> Play: again
    Result --> Title: menu
```

Walk through your own version of this with a finger: every screen needs a way out, "again" should take one key, and no
single accidental key should throw a game away.

## Heuristics for review

Jakob Nielsen's ten usability heuristics (1994) were written for software but apply well. Five that bite in games:

| Heuristic | Game question |
|---|---|
| visibility of system status | do I know whose turn it is and what happened? |
| match with the real world | do icons mean what they look like? |
| error prevention | can a slip end the game? |
| recognition rather than recall | are keys shown, or must I remember them? |
| consistency | does the same key do the same thing everywhere? |

The last is a real constraint in this repository: **M** mutes in many games, but in Breakwater Ledger it repairs, and in
Orbit Pinball it is a flipper, so both mute with **X**. Show the key on screen where conventions break.

## Drawing for one colour

Choose line weights, fill patterns and a black rim around moving figures. Invert a region for selection. Keep the HUD in a
fixed band separated by a line, so that the playfield behind it never fights the text. Use the whole native screen: more
space, not larger pixels.

## Your next step

Take a screenshot of your game, turn it grey and ask someone what they would look at first. If the answer is not the
most important thing, change one element and ask again. Chapter 19 looks behind the screen at how your files are
arranged.

## Further reading

- Erik Fagerholt and Magnus Lorentzon, *Beyond the HUD* (2009).
- Steve Krug, *Don't Make Me Think*.
- WCAG, [web accessibility guidelines](https://www.w3.org/WAI/standards-guidelines/wcag/).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
