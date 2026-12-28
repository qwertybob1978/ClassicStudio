# 30. System tests in an emulator

## Goal

At the end a script drives your program under DOSBox and keeps pictures of the screen.

## Explanation

MS-DOS Panels runs a script: `DWM.EXE /s FILE`. Commands: `wait N`, `settle N`, `key NAME`, `click X Y`, `drag X1 Y1
X2 Y2`, `dump FILE` (the screen as a PBM picture), `stats FILE` and `quit`. See
[the design notes](../../dos-multitasking.md). [`solutions/ch30.dws`](solutions/ch30.dws) opens and closes the Start
menu.

**Design lesson: make the program testable from outside:** fixed window places and keys for every action.

**Coding standard rule.** A test leaves nothing behind that changes the next run.

**Practice: automate the boring check,** not the judgement: a person still looks at new pictures.

**Testing: compare pictures.** Keep a picture you have checked; compare the next run's byte for byte. A clock on the
screen makes pictures differ: hide it or compare a part.

## Follow along

1. Build a desktop project with your program.
2. Copy `DWM.EXE` and `ch30.dws` to a folder and mount it in DOSBox. Run `DWM /s CH30.DWS`.
3. Look at `START.PBM` and `MENU.PBM`.

## Exercises

1. Extend the script: start your program, click its buttons, dump the screen.
2. Add `stats STATS.TXT` and read how much stack your program has left.

## What can go wrong

- Too short a `wait`: the dump shows an unfinished screen. Use `settle`.
