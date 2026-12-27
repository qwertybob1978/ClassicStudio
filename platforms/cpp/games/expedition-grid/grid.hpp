#ifndef CMS_CPP_EXPEDITION_GRID_HPP
#define CMS_CPP_EXPEDITION_GRID_HPP

#include "atlas.hpp"

namespace expedition
{

/**
 * Where a map is on the screen. A map that fits is drawn with doubled tiles, from the column
 * big_column; big_width is the widest such map (a game with a side panel lowers it). No
 * constructor: keep it in static memory.
 */
class GridView
{
  public:
    void place(int big_width, int big_column);
    /** Draws the terrain; glyphs stand for the terrains on the character layer. */
    void draw(int map, const char *glyphs);
    /** Draws a tile of the game's art, or its glyph, on a cell of the map. */
    void cell(int x, int y, int id, char glyph) const;

    int column(int x) const
    {
        return zoom_ == 2 ? big_column_ + 2 * x : x + 1;
    }
    int row(int y) const
    {
        return 2 + y * zoom_;
    }
    int zoom() const
    {
        return zoom_;
    }

  private:
    int big_width_, big_column_, zoom_;
    int loaded_; /* one more than the map whose tiles are defined */
};

} // namespace expedition

#endif
