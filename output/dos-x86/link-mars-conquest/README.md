# Mars Conquest, two machines (graphics) (MS-DOS (FreeRTOS + LVGL))

![Mars Conquest, two machines (graphics)](thumbnail.png)

One player per machine over a null-modem cable (see docs/serial-link.md); without a cable it plays on this machine as before. Prospect the Red Plain, build a legion, and face the Ceres Syndicate in two real-time campaigns.

<!-- no capture -->
No screenshot of this edition yet.

## Download

- [link-mars-conquest.img](link-mars-conquest.img?raw=true)

## Run

Built for: DOS FreeRTOS — 80386 / VGA + VESA (planned, 16 colors).

The `.img` is a data floppy. Write it to a disk, or in DOSBox: `imgmount a <file>.img -t floppy`, `a:`, then run the `.EXE`.

## Source

In ClassicStudio choose **New Project > MS-DOS (FreeRTOS + LVGL) > Mars Conquest, two machines (graphics)**. The images hold only what that project builds: no ROMs and no system software of the machine's maker.
