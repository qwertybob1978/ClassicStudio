# Kiln Circuit, two machines (graphics) (MS-DOS (FreeRTOS + LVGL))

![Kiln Circuit, two machines (graphics)](thumbnail.png)

One player per machine over a null-modem cable (see docs/serial-link.md); without a cable it plays on this machine as before. Box, kick and guard in a best-of-three match against one of five CPU boxers or a friend. Graphical version on the portable graphics layer: tiles and sprites instead of characters.

<!-- no capture -->
No screenshot of this edition yet.

## Download

- [link-kiln-circuit.img](link-kiln-circuit.img?raw=true)

## Run

Built for: DOS FreeRTOS — 80386 / VGA + VESA (planned, 16 colors).

The `.img` is a data floppy. Write it to a disk, or in DOSBox: `imgmount a <file>.img -t floppy`, `a:`, then run the `.EXE`.

## Source

In ClassicStudio choose **New Project > MS-DOS (FreeRTOS + LVGL) > Kiln Circuit, two machines (graphics)**. The images hold only what that project builds: no ROMs and no system software of the machine's maker.
