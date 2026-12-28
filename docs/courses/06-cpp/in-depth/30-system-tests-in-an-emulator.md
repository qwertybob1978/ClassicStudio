# 30. System tests in an emulator: in depth

[Back to the chapter](../30-system-tests-in-an-emulator.md) | Reference material for advanced readers.

## Oracles

A test needs a way to know the right answer, its **oracle**. For an emulated program these are common:

| Oracle | Strength | Weakness |
|---|---|---|
| a marker file written by the program | simple and robust | says only that a point was reached |
| a text file of results | precise | needs code in the program |
| a golden screen image | checks what the user sees | breaks with any intended change |
| comparison with a reference implementation | finds subtle differences | needs the reference |

The repository uses several: `platforms/cpp/build.py` runs programs in DOSBox-X and checks a marker file, and compares the
C++ editions of the spreadsheet and word processor with the C ones on the same input.

## Running without a window

Setting `SDL_VIDEODRIVER=dummy` and `SDL_AUDIODRIVER=dummy` lets SDL-based emulators run without showing a window, which
suits a build server.

## Flakiness

Emulated timing depends on settings (`cycles`) and on the host's load. Prefer waiting for a condition (a stable screen, a
file) to waiting a fixed time, fix the random seed and the clock, and always set a time limit so that a hung run fails.

## Limits

An emulator is a model of a machine. It may forgive what real hardware does not, such as fast access to video memory, so a
final check on real hardware, or on a cycle-accurate emulator, still has value.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
