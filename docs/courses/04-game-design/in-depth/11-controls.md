# In depth: controls and feel

[Back to chapter 11](../11-controls.md) | [Course index](../README.md)

*Background and reference for advanced readers. Nothing on this page is needed to finish the course.*

## The arithmetic of a jump

[ledge_engine.h](../../../../src/ClassicMacIde.Core/Platforms/Source/Games/ledge_engine.h) keeps vertical speed in eighths
of a pixel per frame. Each frame it adds `gravity` to the speed (with a largest falling speed of 40, that is 5 pixels a
frame) and moves the hero that far, carrying the remainder to the next frame. Jumping sets the speed to `-jump_speed`.

In continuous terms the height of a jump with launch speed v and gravity g is about v squared divided by 2g, and the time
to the top about v divided by g. The engine works in whole steps, so the real figures differ a little. The table was
computed by repeating the engine's arithmetic for a jump in open air, back to the starting height.

| `jump_speed` | `gravity` | Height, pixels | Time in the air, frames |
|---|---|---|---|
| 38 (shipped) | 3 (shipped) | 27 | 25 |
| 38 | 2 | 42 | 37 |
| 38 | 4 | 20 | 18 |
| 30 | 3 | 16 | 19 |
| 46 | 3 | 41 | 30 |
| 32 | 2 | 30 | 31 |

Three things follow.

- Height grows with the **square** of the launch speed: a small change does a lot.
- Gravity changes height **and** duration together. To change one and keep the other, change both numbers.
- The last row reaches about the same height as the shipped values (a little more) but hangs a quarter longer: the
  "floaty" jump.

The hero walks `walk_speed` pixels a frame (2 as shipped), so 25 frames in the air carry up to about 50 pixels, against
gaps of at most two cells (16 pixels). The margin is generous on purpose.

A useful design method, described in Kyle Pittman's GDC talk "Building a Better Jump" (2016), is to choose the height
and the time to the top, and **calculate** speed and gravity from them: g = 2h / t squared, v = 2h / t.

## Forgiveness that players do not notice

Widely used techniques in platform games, none of which this engine has at present:

| Name | What it does | Cost |
|---|---|---|
| Coyote time | a jump still works a few frames after walking off a ledge | one counter |
| Jump buffer | a jump pressed just before landing happens on landing | one counter |
| Variable height | releasing early cuts the upward speed | needs key *release* events |
| Fall faster | gravity is larger on the way down | one comparison |
| Corner nudge | a head that clips a corner is moved past it | a few tests |

The first two are about ten lines of C and make an excellent experiment. The engine's hit boxes already forgive: the hero
is tested against walls at points one and six pixels into an eight-pixel cell.

## The keyboard is not a joystick

Many of the repository's engines receive characters rather than "key is down" states. Hence rules such as "the cannon
keeps moving until you press **S**" and "the keeper keeps going until a wall stops it". Pinball keeps a flipper up for a
few frames after each key event, so that key repeat holds it.

Other facts of keyboards:

- **Auto-repeat** begins only after a delay, typically a few hundred milliseconds, so holding a key is not smooth motion.
- **Ghosting and blocking:** keyboards are wired as a matrix, and on many of them certain combinations of three or more
  keys cannot be told apart. Test your two-player layout on real hardware.
- **Layouts differ:** WASD is in another place on a French keyboard. Offer the cursor keys as well, or let keys be
  rebound. Lantern Reach keeps its bindings in `controls.cmcfg`.

## Input, in order

```mermaid
stateDiagram-v2
    [*] --> Ground
    Ground --> Rising: jump
    Ground --> Falling: walk off an edge
    Rising --> Falling: speed turns downward
    Falling --> Ground: feet meet solid
```

The diagram shows the three states of the hero's vertical movement. A jump is accepted only in the state Ground. Coyote
time would accept it for a few frames in Falling after an edge.

## Fitts and Hick, briefly

For pointing devices, **Fitts' law** (1954) says that the time to reach a target grows with distance and shrinks with the
target's size: make frequent buttons large and near. The **Hick-Hyman law** (early 1950s) says that choosing among more
equally likely options takes longer, roughly with the logarithm of their number. Both matter for the toolbar of a game
like Metro Planner, where the mouse and the number keys reach the same ten tools.

## Accessibility of controls

The [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com) list among the basics: allow controls to be
remapped, avoid requiring several keys at once or rapid repeated presses, and let the player adjust the speed where the
game permits. A turn-based mode is the strongest form of the last.

## Further reading

- Steve Swink, *Game Feel*.
- Kyle Pittman, "Math for Game Programmers: Building a Better Jump" (GDC 2016).
- [PC timers and input](../../../retro-reference/pc-timer-input.md) in this repository.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
