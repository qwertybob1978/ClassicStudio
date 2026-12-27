#ifndef CMS_CPP_LINE_SCREEN_HPP
#define CMS_CPP_LINE_SCREEN_HPP

/* One text line API for the table games on the character layer (retro_game.h, 32 of its 40 columns
 * and 16 rows) and on the graphics layer (retro_gfx.h, 32 x 24 cells). A line that has not changed
 * since it was drawn (same column, colour and text, by a 16-bit hash) is not drawn again, which
 * keeps the slow machines usable. No constructor: the program keeps it in static memory and calls
 * clear() before drawing. */

#include <string.h>

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#else
extern "C" {
#include "retro_game.h"
}
#endif

namespace table
{

/* Colours of retro_gfx.h; the character layer ignores them. */
const unsigned char WHITE = 1;
const unsigned char RED = 2;
const unsigned char CYAN = 3;
const unsigned char YELLOW = 7;
const unsigned char GREEN = 13;
const unsigned char GREY = 15;

const int COLUMNS = 32;
#if RETRO_GRAPHICS
const int ROWS = 24;
#else
const int ROWS = 16;
#endif

inline bool is_confirm(int key)
{
    return key == ' ' || key == 'e' || key == 'E' || key == '\r' || key == '\n';
}

class LineScreen
{
  public:
    void clear()
    {
#if RETRO_GRAPHICS
        retro_gfx_clear(RETRO_BLACK);
#else
        retro_clear();
#endif
        memset(hash_, 0, sizeof hash_);
        cleared_ = true;
    }

    /** Draws the text from the column to the right edge and blanks the rest of the line. */
    void line(int column, int row, unsigned char color, const char *text)
    {
        char padded[COLUMNS + 1];
        int n = 0;
        int width = COLUMNS - column;
        unsigned hash = (unsigned)(column * 256u + color + 1u);
        while (text && *text && n < width) {
            padded[n++] = *text++;
        }
        while (n < width) {
            padded[n++] = ' ';
        }
        padded[n] = 0;
        for (n = 0; n < width; ++n) {
            hash = (unsigned)(hash * 31u + (unsigned char)padded[n]);
        }
        if (hash == 0) {
            hash = 1;
        }
        if (hash_[row] == hash) {
            return;
        }
        hash_[row] = hash;
#if RETRO_GRAPHICS
        retro_gfx_text((unsigned char)column, (unsigned char)row, color, padded);
#else
        retro_text((unsigned char)column, (unsigned char)row, padded);
#endif
    }

    /** True once after clear(), for drawing code that keeps what it drew. */
    bool take_cleared()
    {
        bool was = cleared_;
        cleared_ = false;
        return was;
    }

  private:
    unsigned hash_[ROWS];
    bool cleared_;
};

} // namespace table

#endif
