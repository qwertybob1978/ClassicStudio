/* Made from /*@PALETTE_FILE@*/ by the build: edit the colours in the Data editor, not here. */
#ifndef CMS_NES_PALETTE_H
#define CMS_NES_PALETTE_H

static const unsigned char nes_game_palette[16] = { /*@PALETTE@*/ };
/* The colour (0 black, 1..3) that shows a logical colour in each palette, and how far off it is. */
static const unsigned char nes_map[4][16] = {
/*@MAP@*/
};
static const unsigned char nes_cost[4][16] = {
/*@COST@*/
};
/* The palette that writes text in a colour, and palette * 4 + colour of a filled cell. */
static const unsigned char nes_ink[16] = { /*@INK@*/ };
static const unsigned char nes_solid[16] = { /*@SOLID@*/ };

#endif
