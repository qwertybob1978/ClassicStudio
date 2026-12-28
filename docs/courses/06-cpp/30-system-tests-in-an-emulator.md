# 30. System tests in an emulator

## Goal

At the end a script drives your program in DOSBox and keeps pictures of the screen.

## Words you need

- **System test**: a test of the whole program on the machine it is for.
- **Emulator**: a program that behaves like another computer. DOSBox behaves like a DOS PC.
- **Script**: a file with commands that are carried out in order.

## Why test on the machine?

Your unit tests use a fake backend. They cannot see that a label is behind a button, or that the program's stack is too
small on the real system. A system test can.

MS-DOS Panels reads a script when you start it as `DWM.EXE /s FILE`. The commands are:

| Command | What it does |
|---|---|
| `wait N`, `settle N` | wait; `settle` waits for the screen to stop changing |
| `key NAME` | press a key, such as `enter` or `f10` |
| `click X Y`, `drag X1 Y1 X2 Y2` | use the mouse |
| `dump FILE` | save the screen as a PBM picture |
| `stats FILE` | save figures about the tasks |
| `quit` | end the desktop |

[The design notes](../../dos-multitasking.md) say more. This script opens and closes the Start menu:

<!-- quote: docs/courses/06-cpp/solutions/ch30.dws -->
```
wait 40
settle 8
dump START.PBM
key f10
settle 8
dump MENU.PBM
```

```mermaid
sequenceDiagram
    participant Script
    participant Desktop
    participant File
    Script->>Desktop: key f10
    Script->>Desktop: settle 8
    Script->>Desktop: dump MENU.PBM
    Desktop->>File: picture of the screen
```

## Comparing pictures

Keep a picture that you have looked at and found right. Compare the next run with it, byte for byte. If they differ,
look: is it a fault, or a change you wanted? The script does the boring part; the judgement stays yours. A clock on the
screen makes every picture different, so hide it or compare only a part.

Give your program fixed window places and a key for each action, so that a script can use it. Let a test leave nothing
behind that changes the next run.

## Follow along

1. Build a desktop project with your program.
2. Copy `DWM.EXE` and `ch30.dws` into one folder, mount it in DOSBox and run `DWM /s CH30.DWS`.
3. Look at `START.PBM` and `MENU.PBM`.

## Exercises

1. **Your program.** Extend the script: start your program, click its buttons, save the screen.
2. **Stack.** Add `stats STATS.TXT` and read how much stack your program has left.

[`solutions/ch30.dws`](solutions/ch30.dws) and [notes](solutions/30-system-tests-in-an-emulator.md)

## Common mistakes

- Too short a `wait`: the picture shows a screen that was not ready. Use `settle`.

**In depth:** [background and reference for advanced readers](in-depth/30-system-tests-in-an-emulator.md).

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../LICENSE.md).*
