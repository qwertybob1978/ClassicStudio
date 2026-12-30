/* /*@PROJECT_NAME@*/ - Hi-Res graphics on the Apple II: a box moving across the screen (cc65). */
#include <conio.h>
#include <apple2.h>

#define HGR_BASE 0x2000

static unsigned char *row_address(unsigned char y)
{
    return (unsigned char *)(HGR_BASE + ((unsigned)(y & 7) << 10) +
        ((unsigned)((y >> 3) & 7) << 7) + (unsigned)(y >> 6) * 40);
}

static void clear_screen(void)
{
    unsigned char y, x;
    for (y = 0; y < 192; ++y) {
        unsigned char *row = row_address(y);
        for (x = 0; x < 40; ++x) row[x] = 0;
    }
}

static void draw_box(unsigned char col, unsigned char top, unsigned char value)
{
    unsigned char y;
    for (y = top; y < top + 16; ++y) {
        unsigned char *row = row_address(y);
        row[col] = value;
        row[col + 1] = value;
    }
}

int main(void)
{
    unsigned char col = 0;
    clear_screen();
    *(volatile unsigned char *)0xC050 = 0; /* graphics */
    *(volatile unsigned char *)0xC052 = 0; /* full screen */
    *(volatile unsigned char *)0xC057 = 0; /* Hi-Res */
    for (;;) {
        unsigned int wait;
        draw_box(col, 88, 0x2A);
        for (wait = 0; wait < 2000; ++wait) {
        }
        draw_box(col, 88, 0);
        col = (unsigned char)((col + 1) % 38);
    }
}
