#ifndef CMS_CPP_EXPEDITION_SCREEN_HPP
#define CMS_CPP_EXPEDITION_SCREEN_HPP

/* The screen of the expedition games: text, numbers and tiles, on the graphics or character layer. */

namespace expedition
{
namespace screen
{

#if RETRO_GRAPHICS
/* The map is drawn with doubled tiles and the lines below it sit lower. */
inline int row(int, int tall)
{
    return tall;
}
#else
inline int row(int compact, int)
{
    return compact;
}
#endif

bool open(const char *title);
void close();

/** Loads the art of the game, and on 1-bit screens its own pictures. */
void define_art();

/**
 * Starts a picture. With cells, only what changed since the last picture of cells is drawn, where
 * the build asks for that (RETRO_GFX_CELL_DIFF); without, the screen is cleared.
 */
void begin(bool cells);
void end();
void clear();

void text(int x, int y, unsigned char color, const char *text);
void number(int x, int y, int value);

#if RETRO_GRAPHICS
void tile(int x, int y, int id);
/** An 8 by 8 picture of the game's art. */
const unsigned char *art(int index);
/** Makes the four tiles of the doubled picture of tile i. */
void define_big(unsigned char i, const unsigned char *pixels);
/** The first of those four tiles. */
inline int big_tile(int i)
{
    return 64 + 4 * i;
}
/** A frame of size by size cells drawn over the cells of this picture. */
void outline(int col, int row, int size);
/** The tiles were defined anew: the next picture of cells draws everything. */
void forget();
#endif

} // namespace screen
} // namespace expedition

#endif
