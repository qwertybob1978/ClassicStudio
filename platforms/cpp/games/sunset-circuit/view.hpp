#ifndef CMS_CPP_RACE_VIEW_HPP
#define CMS_CPP_RACE_VIEW_HPP

/* Sunset Circuit on the graphics layer: the sky once, the road every frame from the slices (fills
 * per band, or tiles in the reduced edition), cars and roadside objects as sprites in three sizes,
 * the player's car at the bottom. The view never presents. */

#include "world.hpp"

namespace race
{

class View
{
  public:
    bool open(const char *title);
    void draw_all();
    void draw_frame(World &world, bool paused);

  private:
    void draw_horizon();
    void draw_road(const World &world);
    void draw_rivals(const World &world);
    void draw_objects(const World &world);
    void draw_hud(const World &world, bool paused);
    void put(int slot, int column, int row, int width, unsigned char color, const char *text);

#ifdef RACE_REDUCED
    unsigned char shown_[BANDS][32];
    unsigned short signature_[BANDS];
#endif
    char last_[6][33]; /* a status line is only redrawn when its text changed */
    unsigned char mono_;
};

} // namespace race

#endif
