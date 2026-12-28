# 24. System testing in emulators and automation: in depth

[Back to the chapter](../24-system-testing.md) | [Course index](../README.md)

Welcome. A whole program in an emulator can be tested by a script, which saves you much repeated typing. It also has
limits that you should know, so that a green result does not promise more than it can.

## Levels of fidelity

Why does this matter? Each stand-in can only find faults in the things it imitates faithfully.

| Stand-in | Faithful in | Not faithful in |
|---|---|---|
| Host build | logic | integer widths, memory, hardware, timing |
| Operating system emulator (DOSBox) | DOS services, common video and sound | exact timing, rare hardware, real BIOS quirks |
| Machine emulator (PCem, 86Box, WinUAE, VICE, MAME) | chips, firmware, much of the timing | wear, analogue behaviour, some undocumented effects |
| Real hardware | everything on **that** unit | other revisions and cards |

An emulator has faults of its own. When it disagrees with hardware, hardware is right; record the difference. DOSBox in
particular aims at running software, not at reproducing a specific PC, so performance numbers from it say little about a
real 8088. Machine emulators need ROM images, which are subject to copyright: supply your own and keep them out of the
repository.

## Driving a program

To automate a program you need a way in and a way out. Here are the usual ones.

| Channel in | Channel out |
|---|---|
| script read by the program itself (`DWM /s FILE`) | files it writes (`dump`, `stats`) |
| keys injected by the host or emulator | screenshots, serial output |
| command line in an autostart file | exit code, log file |
| emulator debugger or scripting | memory inspection |

A **test hook** inside the product is the most robust, because it can wait for a state instead of guessing a time. Its
price: extra code in the product, or a test build that differs from the shipped one.

## Judging the result

- **State assertions** (score, ending, screen text) are stable and say what is wrong.
- **Golden images** catch visual faults and break on any change; compare in an exact, deterministic mode, review new
  images by eye, and keep their number small.
- **Absence of a crash** is the weakest check, though not worthless.

The Tests pane of this IDE builds the game **for the host** with gcc and plays scripts there. So those scripts check game
logic, not the DOS or Commodore program. Know which of your "system tests" run the real binary.

## Waiting

Fixed delays are either too short (flaky) or too long (slow). Prefer: wait until a file appears, until a marker is
printed, or until the program's own tick count, with an overall time limit so that a hang becomes a failure.

```mermaid
flowchart TB
  start[Start emulator] --> wait[Wait for marker]
  wait -->|marker seen| check[Check output files]
  wait -->|time limit| fail[Fail and save evidence]
  check --> stop[Stop the emulator]
  fail --> stop
```

The diagram shows a run that waits for a marker, checks the output or records a failure, and in both cases stops the
emulator that it started.

Stop only what the run started, and clean up the files it wrote, or the next run inherits them.

## Record and replay

Recorded sessions are quick to create and hard to maintain: they describe keystrokes, not intent. Refactor them into
named steps. For games with randomness, fix the seed; for real-time games, count frames, not seconds.

## What stays manual

Sound quality, flicker, readability on a real screen, the feel of controls, and exploratory testing: a time-boxed session
with a written **charter** ("explore saving with full and write-protected discs") and notes, as in James and Jonathan
Bach's session-based test management.

## Further reading

- The documentation of your emulator, especially its debugger.
- Elisabeth Hendrickson, *Explore It!*
- Mark Fewster and Dorothy Graham, *Software Test Automation*.

## Your next step

Automate the one check you repeat most often by hand. Keep it short, and give it a time limit. Then enjoy not doing it
yourself any more.

[Previous in depth](23-integration.md) | [Back to the chapter](../24-system-testing.md) | [Course index](../README.md) | [Next in depth](25-nonfunctional.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
