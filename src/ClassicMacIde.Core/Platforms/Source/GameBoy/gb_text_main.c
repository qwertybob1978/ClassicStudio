/* /*@TITLE@*/ - a text screen program for the Game Boy (GBDK-2020). */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>

void main(void)
{
    /* A colour-only cartridge starts with all-white palettes: load the four shades. */
    if (_cpu == CGB_TYPE) cgb_compatibility();
    gotoxy(0, 1);
    printf("/*@TITLE@*/");
    gotoxy(0, 4);
    printf("HELLO FROM A\nGAME BOY.");
    gotoxy(0, 8);
    printf("PRESS A");
    while (!(joypad() & J_A)) vsync();
    gotoxy(0, 10);
    printf("GOODBYE.");
    for (;;) vsync();
}
