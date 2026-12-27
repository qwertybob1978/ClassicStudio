/* The map of a grid game on the screen. */
#include "grid.hpp"

#include "screen.hpp"
#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#endif

namespace expedition
{

void GridView::place(int big_width, int big_column)
{
    big_width_ = big_width;
    big_column_ = big_column;
    zoom_ = 1;
    loaded_ = 0;
}

void GridView::cell(int x, int y, int id, char glyph) const
{
#if RETRO_GRAPHICS
    (void)glyph;
    if (zoom_ == 2) {
        int q;
        for (q = 0; q < 4; ++q) {
            screen::tile(column(x) + (q & 1), row(y) + (q >> 1), screen::big_tile(id) + q);
        }
        return;
    }
    screen::tile(column(x), row(y), id);
#else
    char line[2];
    (void)id;
    line[0] = glyph;
    line[1] = 0;
    screen::text(column(x), row(y), 1, line);
#endif
}

void GridView::draw(int map, const char *glyphs)
{
    int x, y;
#if RETRO_GRAPHICS
    /* A map is doubled when it fits 24 x 16 cells beside its text. */
    zoom_ = atlas::width(map) <= big_width_ && atlas::height(map) <= 8 ? 2 : 1;
    if (loaded_ != map + 1) {
        for (x = 0; x < 8; ++x) {
            retro_gfx_define_tile((unsigned char)x, atlas::picture(map, x));
            screen::define_big((unsigned char)x, atlas::picture(map, x));
        }
        loaded_ = map + 1;
        screen::forget();
    }
#endif
    for (y = 0; y < atlas::height(map); ++y) {
        for (x = 0; x < atlas::width(map); ++x) {
            int id = atlas::terrain(map, x, y);
            cell(x, y, id, glyphs[id]);
        }
    }
}

} // namespace expedition
