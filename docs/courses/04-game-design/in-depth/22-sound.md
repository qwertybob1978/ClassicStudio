# In depth: sound and music

[Back to chapter 22](../22-sound.md) | [Course index](../README.md)

Welcome. Sound can tell your player things that the screen cannot, and even one voice can do a lot. This page covers the
chips, the shape of a note, pitch, timing and rights. Listen along with the examples if you can; none of it is required.

## Sound hardware

Look up your machine here before you compose, so that you do not write three parts for a single voice.

| Device | How it makes sound | Voices |
|---|---|---|
| PC speaker | a timer drives the speaker with a square wave | 1 |
| AdLib (Yamaha OPL2) | two-operator FM synthesis | 9 (or 6 plus drums) |
| AY-3-8910 and relatives | square waves and noise | 3 |
| SID (C64) | oscillators with four waveforms, envelopes and a filter | 3 |
| NES APU | two pulse, triangle, noise, samples | 5 |
| Paula (Amiga) | 8-bit sample playback by hardware | 4 |

On the PC the speaker's pitch comes from timer channel 2, fed by a clock of about 1.19 MHz: the divisor is that clock
divided by the wanted frequency. Details are in the [PC sound reference](../../../retro-reference/pc-sound.md).

## Envelopes

A note's loudness over time is its **envelope**, often described as attack, decay, sustain, release. It is worth playing
with, because it changes a sound's character more than you might expect.

```mermaid
stateDiagram-v2
    [*] --> Attack: note starts
    Attack --> Decay: peak reached
    Decay --> Sustain: level reached
    Sustain --> Release: note ends
    Release --> [*]: silent
```

Every note passes through these four stages. A click or explosion has a sharp attack and no sustain, while an organ
holds its sustain for a long time.

## Pitch

In equal temperament each semitone multiplies the frequency by the twelfth root of 2 (about 1.0595), and the usual
reference is A above middle C at 440 Hz. Old programs keep a **table** of frequency register values for one octave and
shift for the others. For AdLib the reference page gives the formula for the F-number.

## Tempo and video frames

The repository's tunes count tempo in screen frames, written for 50 Hz, so a 60 Hz screen plays them about 20 % faster
(60 / 50 = 1.2). Commodore and Amiga programmers met this with PAL and NTSC machines. A timer independent of the screen
avoids it, where the machine has one to spare.

## Sharing voices

With few voices you have to choose what matters most at each moment.

| Policy | Result |
|---|---|
| reserve a channel for effects | music always intact; fewer music voices |
| steal a music voice for an effect | full music until something happens; holes in the tune |
| priorities | an explosion may cut a click, not the reverse |
| no music during play | silence makes effects stand out |

On one voice the choice is stark: tune or effects, or a tune that breaks off for each effect. The repository keeps a
[voice budget](../../../developerManual.md#music-and-voice-budget), and Cellar Chase plays its frequent dot blip only when
more than one voice exists (`RETRO_GFX_VOICES > 1` in `maze_main.c`).

## Cost in time and memory

Sound code competes with everything else: the racing manual counts about 1.2 KB on the C64. An interrupt-driven player
keeps time while the game is busy; one called from the main loop slows down when the game does. Samples sound rich and are
large: one second at 8 kHz and 8 bits is about 8 KB.

## Music as design

- A loop heard for the tenth minute should be calm and long; puzzle games are kinder with silence as an option.
- Koji Kondo's work on *Super Mario Bros.* is a much studied example of music built around the rhythm of play.
- A rising tempo signals urgency; in *Space Invaders* the four-note march quickens as the invaders do.
- Always offer a mute key, and separate controls for music and effects if possible, as Mars Conquest's **M** does.

## Rights

Old compositions can be out of copyright while a particular arrangement or recording is not. The sound tutorial names the
sources of its public-domain pieces; do the same.

## Listen, do not assume

Please trust your ears over your tests here: a sound document that passes its tests can still be wrong to the ear.
Several manuals here say openly that their audio was checked by rendering tests and compiling, not by listening. Listen
on the target before release.

## Your next step

Make one effect in three versions by changing only its envelope, and ask a friend which one means "well done". You may
be surprised by the answer. Chapter 23 returns to numbers and tables.

## Further reading

- Karen Collins, *Game Sound* (2008).
- [Sound tutorial](../../../sound-tutorial.md) in this repository.
- The data sheets of the SID and OPL chips.

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
