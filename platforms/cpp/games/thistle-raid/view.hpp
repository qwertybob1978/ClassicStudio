/* Thistle Raid: the valley drawn as a diagonal strip of diamonds that scrolls down to the left while
 * the plane climbs to the right. Every picture is a sprite of thistle.cmsprites (colour) or
 * thistle_mono.cmsprites (the native 1-bit editions), exported to thistle_art.h. */
#ifndef CMS_CPP_THISTLE_VIEW_HPP
#define CMS_CPP_THISTLE_VIEW_HPP

#include "flight_edition.h"
#include "raid.hpp"

namespace thistle
{

enum { ERASE_MAX = 220 };

/** Draws the title page, the briefing or the flight. The caller shows the frame. */
class View
{
public:
    void start();
    void draw(const Raid &raid);

private:
    void clipped(short x, short y, short w, short h, unsigned char color);
    void art(unsigned char id, short x, short y);
    short screen_x(long along, short across) const;
    short screen_y(long along, short across) const;
    long relative(long along) const;
    void ground(const Raid &raid);
    void plane(const Raid &raid);
    void weapons(const Raid &raid);
    void hud(const Raid &raid);
    void flight_page(const Raid &raid);
    void text_page(const Raid &raid);

    long camera_;
    unsigned char shown_mode_, frame_count_;
#if !FLIGHT_MONO
    short erase_[ERASE_MAX][4];
    unsigned char erase_count_;
#endif
    signed char art_of_[128];
    unsigned char art_of_ready_;
};

} // namespace thistle

#endif
