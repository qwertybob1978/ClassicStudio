/* Ridgefall: the frame and its palette. The frame is a chunky buffer of colour codes (rt_view);
 * the front end puts it on its screen. */
#ifndef CMS_CPP_RIDGE_PAINT_HPP
#define CMS_CPP_RIDGE_PAINT_HPP

#include "ridge.hpp"

namespace ridge
{

enum { SPRITE_KEY = 15, WHITE = 1, BLACK = 0 };

/** Draws into one view. */
class Painter
{
public:
    explicit Painter(const rt_view &view) : view_(view) {}

    void text(int x, int y, const char *s, int colour);
    void box(int x, int y, int width, int height, int colour);
    /** The whole frame of a tick: the landscape, the things, the sights and the instruments. */
    void draw(const Game &game, const rt_map &map);

private:
    Painter(const Painter &);
    Painter &operator=(const Painter &);

    void number(int x, int y, const char *label, long value, int colour);
    void overhead_map(const Game &game, const rt_map &map);
    void weapon(const Game &game);
    void things(const Game &game, const rt_map &map, const rt_camera &camera);
    void message(const char *words);
    unsigned char RT_FAR *at(int x, int y) const;

    const rt_view &view_;
};

/** The 256 colours of a mission, 8 bits each of red, green and blue; phase moves the water. */
void palette(unsigned char *rgb, int mission, int phase);

} // namespace ridge

#endif
