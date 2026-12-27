/* The screen of HCM: graphics with pictures, or text. */
#include "screen.hpp"

#if defined(CMS_HCM_PICTURES)
#include "cms_gfx.hpp"
#include "hcm_art.h"
#elif defined(RETRO_GRAPHICS)
/* The Game Test driver can observe a text workspace on the host. */
#include "cms_gfx.hpp"
#else
extern "C" {
#include "retro_game.h"
}
#ifdef HCM_TERMINAL_ART
#include "hcm_terminal.h"
#endif
#endif

#ifndef HCM_PICTURE_TITLE
#define HCM_PICTURE_TITLE 7
#define HCM_PICTURE_MACHINE 8
#define HCM_PICTURE_MEDIA 17
#endif

#if defined(CMS_HCM_PICTURES) && defined(HCM_PICTURE_PALETTES) && !defined(RETRO_TEST_HOOKS)
/* The Amiga loads each picture's own 32 colours; the 8 interface pens never change. */
extern "C" void retro_gfx_amiga_palette(const unsigned char *rgb4);
#define CMS_HCM_SET_PALETTE(id) retro_gfx_amiga_palette(hcm_picture_rgb4 + (unsigned)(id)*64)
#else
#define CMS_HCM_SET_PALETTE(id) ((void)0)
#endif

namespace hcm
{
namespace screen
{

#ifdef CMS_HCM_PICTURES
namespace
{

const unsigned char COLORS[] = {RETRO_WHITE, RETRO_YELLOW, RETRO_CYAN};

/* The rows the text of a page with a picture moves down. */
int shift(Page page)
{
    return page == TITLE || page == BRIEF || page == ROOM || page == EXHIBIT || page == CONFIRM ||
                   page == RESULT
               ? 9
               : 0;
}

void tiles(int id, int column, int row)
{
    const unsigned char HCM_ART_STORAGE *packed = hcm_pictures[id].tiles;
    const int width = hcm_pictures[id].width;
    const int height = hcm_pictures[id].height;
    unsigned char pixels[64];
    int x, y, i;

    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
#if HCM_ART_BITS == 1
            for (i = 0; i < 64; ++i) {
                pixels[i] = packed[i >> 3] & (0x80 >> (i & 7)) ? RETRO_WHITE : RETRO_BLACK;
            }
            packed += 8;
#elif HCM_ART_BITS == 4
            for (i = 0; i < 64; i += 2) {
                pixels[i] = (unsigned char)(*packed >> 4);
                pixels[i + 1] = (unsigned char)(*packed++ & 15);
            }
#else
            for (i = 0; i < 64; ++i) {
                pixels[i] = *packed++;
            }
#endif
            retro_gfx_define_tile(0, pixels);
            retro_gfx_tile((unsigned char)(column + x), (unsigned char)(row + y), 0);
        }
    }
}

} // namespace
#endif

void clear()
{
#if defined(RETRO_GRAPHICS)
    retro_gfx_clear(RETRO_BLACK); /* no accent bars: text uses the top and bottom rows */
#else
    retro_clear();
#endif
}

void line(const Museum &museum, int row, Tone tone, const char *text)
{
#if defined(CMS_HCM_PICTURES)
    if (row > 0) {
        row += shift(museum.page());
    }
    retro_gfx_text(1, (unsigned char)row, COLORS[tone], text);
#elif defined(RETRO_GRAPHICS)
    (void)museum;
    (void)tone;
    retro_gfx_text(1, (unsigned char)row, RETRO_WHITE, text);
#else
    (void)museum;
    (void)tone;
    retro_text(1, (unsigned char)row, text);
#endif
}

void side(int row, Tone tone, const char *text)
{
#ifdef CMS_HCM_PICTURES
    char cut[15];
    int i = 0;
    while (text[i] && i < 14) {
        cut[i] = text[i];
        ++i;
    }
    cut[i] = 0;
    retro_gfx_text(18, (unsigned char)(1 + row), COLORS[tone], cut);
#else
    (void)row;
    (void)tone;
    (void)text;
#endif
}

/* Green, then yellow, then red. */
void bar(int value, int total)
{
#ifdef CMS_HCM_PICTURES
    short width = (short)((unsigned short)value * 100 / (total ? total : 1));
    retro_gfx_frame(143, 32, 106, 8, RETRO_LIGHT_GREY);
    retro_gfx_fill(146, 35, width, 2,
                   width > 50   ? RETRO_GREEN
                   : width > 25 ? RETRO_YELLOW
                                : RETRO_RED);
#else
    (void)value;
    (void)total;
#endif
}

void picture(int id)
{
#if defined(CMS_HCM_PICTURES)
    int width = hcm_pictures[id].width;
    int height = hcm_pictures[id].height;
    if (!width) {
        return; /* a picture of width 0 is not in this edition */
    }
    CMS_HCM_SET_PALETTE(id);
    retro_gfx_frame(7, 7, 130, 73, RETRO_LIGHT_BLUE);
    tiles(id, 1 + (16 - width) / 2, 1 + (9 - height) / 2);
#elif !defined(RETRO_GRAPHICS) && defined(HCM_TERMINAL_ART)
    hcm_illustrate((unsigned char)id);
#else
    (void)id;
#endif
}

int title_picture()
{
    return HCM_PICTURE_TITLE;
}

int machine_picture()
{
    return HCM_PICTURE_MACHINE;
}

int medium_picture()
{
    return HCM_PICTURE_MEDIA;
}

} // namespace screen
} // namespace hcm
