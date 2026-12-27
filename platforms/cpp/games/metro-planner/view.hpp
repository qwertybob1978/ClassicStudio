/* Metro Planner: the screen. The 32 x 18 city map fills rows 1..18, row 19 holds the demand bars,
 * the tax and approval figures and the population history, row 20 the tool palette, rows 21..23
 * the information, message and help lines. */
#ifndef CMS_CPP_METRO_VIEW_HPP
#define CMS_CPP_METRO_VIEW_HPP

#include "city.hpp"

namespace metro
{

enum { MAP_ROW = 1, TOOLBAR_ROW = 20 };

/** Draws the city, repainting only the map cells that changed. */
class View
{
public:
    /** Opens the screen and defines the pictures. False when the screen cannot be opened. */
    bool open(const char *title);
    void draw(const City &city);
    void draw_cursor(const City &city);

private:
    void draw_map(const City &city);
    void draw_history(const City &city);
    void draw_toolbar(const City &city);

    unsigned char shown_[CELLS];
    unsigned char toolbar_drawn_;
    unsigned char drawn_tool_;
};

} // namespace metro

#endif
