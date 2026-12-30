/* /*@TITLE@*/ - a text program for the Sega Master System and Game Gear. The screen is used as a tile text
 * screen: 32 x 24 characters on the Master System, 20 x 18 on the Game Gear. The message is read from bank2.c. */
#include "retro_gfx.h"
#include "retro_sega.h"

extern const char bank2_message[];

int main(void)
{
    retro_gfx_open("/*@TITLE@*/");
    retro_gfx_text(0, 1, RETRO_YELLOW, "/*@TITLE@*/");
    SMS_mapROMBank(2);
    retro_gfx_text(0, 3, RETRO_WHITE, bank2_message);
    retro_gfx_text(0, 6, RETRO_LIGHT_GREEN, "PRESS BUTTON 1");
    while (retro_gfx_poll_key() != ' ') retro_gfx_present();
    retro_gfx_text(0, 8, RETRO_WHITE, "THANK YOU");
    for (;;) retro_gfx_present();
}
