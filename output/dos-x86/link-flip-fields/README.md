# Flip Fields, two machines (graphics) (MS-DOS (FreeRTOS + LVGL))

![Flip Fields, two machines (graphics)](thumbnail.png)

One player per machine over a null-modem cable (see docs/serial-link.md); without a cable it plays on this machine as before. Trap and flip your rival's discs on an 8 x 8 board against a computer opponent with three levels, or play two players. Graphical version on the portable graphics layer: tiles and sprites instead of characters.

<!-- no capture -->
No screenshot of this edition yet.

## Download

- [link-flip-fields.img](link-flip-fields.img?raw=true)

## Run

Built for: DOS FreeRTOS — 80386 / VGA + VESA (planned, 16 colors).

The `.img` is a data floppy. Write it to a disk, or in DOSBox: `imgmount a <file>.img -t floppy`, `a:`, then run the `.EXE`.

## Source

In ClassicStudio choose **New Project > MS-DOS (FreeRTOS + LVGL) > Flip Fields, two machines (graphics)**. The images hold only what that project builds: no ROMs and no system software of the machine's maker.
