/* Split screen: the picture of split_screen.h above, its text below. The screen is designed in the Split screen
   editor (assets/split/screen.cmsplit). VIC bank 2: bitmap $A000, screen matrix $8C00, character set $9800 (the
   lower case ROM set). The program and its data must end below $8C00. */
#include <conio.h>
#include <string.h>
#include "split_screen.h"

#define MATRIX ((unsigned char *)0x8C00)
#define BITMAP ((unsigned char *)0xA000)
#define COLOR  ((unsigned char *)0xD800)
#define CHARSET 0x9800

extern unsigned char _BSS_RUN__[], _BSS_SIZE__[];

int main(void)
{
    static split_part top, bottom;

    if ((unsigned int)_BSS_RUN__ + (unsigned int)_BSS_SIZE__ > 0x8C00u) {
        cputs("Program too large for the split screen.");
        cgetc();
        return 1;
    }
    memcpy(MATRIX, split_matrix, 1000);
    memcpy(COLOR, split_color, 1000);
#if SPLIT_TOP_BITMAP
    memcpy(BITMAP, split_bitmap_top, sizeof split_bitmap_top);
#endif
#if SPLIT_BOTTOM_BITMAP
    memcpy(BITMAP + SPLIT_ROW * 320u, split_bitmap_bottom, sizeof split_bitmap_bottom);
#endif
    top.mode = SPLIT_TOP_MODE;
    top.screen = (unsigned int)MATRIX;
    top.data = SPLIT_TOP_BITMAP ? (unsigned int)BITMAP : CHARSET;
    top.border = SPLIT_TOP_BORDER;
    top.background = SPLIT_TOP_BACKGROUND;
    bottom.mode = SPLIT_BOTTOM_MODE;
    bottom.screen = (unsigned int)MATRIX;
    bottom.data = SPLIT_BOTTOM_BITMAP ? (unsigned int)BITMAP : CHARSET;
    bottom.border = SPLIT_BOTTOM_BORDER;
    bottom.background = SPLIT_BOTTOM_BACKGROUND;

    split_start(SPLIT_ROW, &top, &bottom);
    cgetc();
    split_stop();
    clrscr();
    return 0;
}

