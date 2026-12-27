#ifndef CMS_CPP_EXPEDITION_ATLAS_HPP
#define CMS_CPP_EXPEDITION_ATLAS_HPP

/* The maps of a grid game, made from its assets (expedition_maps.h). */

namespace expedition
{
namespace atlas
{

const unsigned char WALL = 1;

/* The four ways: up, down, left, right. */
extern const signed char STEP_X[4];
extern const signed char STEP_Y[4];

int maps();
int width(int map);
int height(int map);
/** The terrain of a cell; outside the map is wall. */
unsigned char terrain(int map, int x, int y);
#if RETRO_GRAPHICS
/** The picture of a terrain of a map, 8 by 8. */
const unsigned char *picture(int map, int id);
#endif

} // namespace atlas
} // namespace expedition

/** The direction held, as an index of STEP_X and STEP_Y, or -1; for a game with those bindings. */
#define CMS_DIRECTION(input)                                                                       \
    (CMS_HAS(input, up)      ? 0                                                                   \
     : CMS_HAS(input, down)  ? 1                                                                   \
     : CMS_HAS(input, left)  ? 2                                                                   \
     : CMS_HAS(input, right) ? 3                                                                   \
                             : -1)

#endif
