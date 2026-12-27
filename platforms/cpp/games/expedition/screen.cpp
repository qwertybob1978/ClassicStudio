/* The screen of the expedition games. */
#include "screen.hpp"

#if RETRO_GRAPHICS
#include <string.h>

#include "cms_gfx.hpp"
#include "expedition_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif
#ifdef RETRO_GFX_CELL_DIFF
#define CMS_EXPEDITION_CELLS 1
#endif
#else
extern "C" {
#include "retro_game.h"
}
#endif

namespace expedition
{
namespace screen
{

#ifdef CMS_EXPEDITION_CELLS
namespace
{

/* Zero is the clear background. Tiles use 1..256, text uses 0x1000 plus pen and character. */
unsigned short drawn_cells[RETRO_GFX_ROWS][RETRO_GFX_COLS];
unsigned short next_cells[RETRO_GFX_ROWS][RETRO_GFX_COLS];
bool diffing, cells_valid;
int outline_col, outline_row, outline_size;

void draw_cell(unsigned char x, unsigned char y, unsigned short value)
{
    if (value == 0) {
        retro_gfx_fill((short)(x * 8), (short)(y * 8), 8, 8, 0);
    } else if (value < 0x1000u) {
        retro_gfx_tile(x, y, (unsigned char)(value - 1));
    } else {
        char glyph[2];
        glyph[0] = (char)value;
        glyph[1] = 0;
        retro_gfx_text(x, y, (unsigned char)((value >> 8) & 15), glyph);
    }
}

} // namespace
#endif

bool open(const char *title)
{
#if RETRO_GRAPHICS
    return retro_gfx_open(title) == 0;
#else
    return retro_open(title) != 0;
#endif
}

void close()
{
#if RETRO_GRAPHICS
    retro_gfx_close();
#else
    retro_close();
#endif
}

void define_art()
{
#if RETRO_GRAPHICS
    unsigned char i;
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the whole native screen */
#endif
    for (i = 0; i < ART_COUNT; ++i) {
        retro_gfx_define_tile(i, art_pixels[i]);
        if (i < 16) {
            define_big(i, art_pixels[i]);
        }
    }
#endif
}

void clear()
{
#if RETRO_GRAPHICS
    retro_gfx_clear(0);
#else
    retro_clear();
#endif
}

void begin(bool cells)
{
#ifdef CMS_EXPEDITION_CELLS
    diffing = cells;
    if (diffing) {
        memset(next_cells, 0, sizeof next_cells);
        outline_row = RETRO_GFX_ROWS;
    } else {
        cells_valid = false;
        retro_gfx_clear(0);
    }
#else
    (void)cells;
    clear();
#endif
}

void end()
{
#ifdef CMS_EXPEDITION_CELLS
    unsigned char x, y;
    if (!diffing) {
        return;
    }
    if (!cells_valid) {
        retro_gfx_clear(0);
        memset(drawn_cells, 0, sizeof drawn_cells);
        cells_valid = true;
    }
    for (y = 0; y < RETRO_GFX_ROWS; ++y) {
        for (x = 0; x < RETRO_GFX_COLS; ++x) {
            unsigned short value = next_cells[y][x];
            if (drawn_cells[y][x] != value) {
                drawn_cells[y][x] = value;
                draw_cell(x, y, value);
            }
        }
    }
    if (outline_row < RETRO_GFX_ROWS) {
        retro_gfx_frame((short)(outline_col * 8), (short)(outline_row * 8),
                        (short)(outline_size * 8), (short)(outline_size * 8), 7);
        /* The tiles under the frame are drawn again next time, even if unchanged. */
        for (y = 0; y < outline_size; ++y) {
            for (x = 0; x < outline_size; ++x) {
                drawn_cells[outline_row + y][outline_col + x] = 0xffffu;
            }
        }
    }
#endif
}

void text(int x, int y, unsigned char color, const char *text)
{
#ifdef CMS_EXPEDITION_CELLS
    if (diffing) {
        if (y < RETRO_GFX_ROWS) {
            while (*text && x < RETRO_GFX_COLS) {
                next_cells[y][x++] =
                    (unsigned short)(0x1000u | ((unsigned)color << 8) | (unsigned char)*text++);
            }
        }
        return;
    }
#endif
#if RETRO_GRAPHICS
    retro_gfx_text((unsigned char)x, (unsigned char)y, color, text);
#else
    (void)color;
    retro_text((unsigned char)x, (unsigned char)y, text);
#endif
}

/* Small numbers without a formatted output library in the program. */
void number(int x, int y, int value)
{
    char line[5];
    int i = 4;
    line[i] = 0;
    do {
        line[--i] = (char)('0' + value % 10);
        value /= 10;
    } while (value && i);
    text(x, y, 1, line + i);
}

#if RETRO_GRAPHICS
void tile(int x, int y, int id)
{
#ifdef CMS_EXPEDITION_CELLS
    if (diffing) {
        if (x >= 0 && x < RETRO_GFX_COLS && y >= 0 && y < RETRO_GFX_ROWS) {
            next_cells[y][x] = (unsigned short)(id + 1);
        }
        return;
    }
#endif
    retro_gfx_tile((unsigned char)x, (unsigned char)y, (unsigned char)id);
}

const unsigned char *art(int index)
{
    return art_pixels[index];
}

void define_big(unsigned char i, const unsigned char *pixels)
{
    unsigned char big[64];
    int quarter, p;
    for (quarter = 0; quarter < 4; ++quarter) {
        for (p = 0; p < 64; ++p) {
            big[p] = pixels[(((quarter & 2) * 4 + (p >> 3)) >> 1) * 8 +
                            (((quarter & 1) * 8 + (p & 7)) >> 1)];
        }
        retro_gfx_define_tile((unsigned char)(big_tile(i) + quarter), big);
    }
}

void outline(int col, int row, int size)
{
#ifdef CMS_EXPEDITION_CELLS
    outline_col = col;
    outline_row = row;
    outline_size = size;
#else
    retro_gfx_frame((short)(col * 8), (short)(row * 8), (short)(size * 8), (short)(size * 8), 7);
#endif
}

void forget()
{
#ifdef CMS_EXPEDITION_CELLS
    cells_valid = false;
#endif
}
#endif

} // namespace screen
} // namespace expedition
