/* The maps of a grid game. */
#include "atlas.hpp"

#include "expedition_maps.h"

namespace expedition
{
namespace atlas
{

const signed char STEP_X[4] = {0, 0, -1, 1};
const signed char STEP_Y[4] = {-1, 1, 0, 0};

int maps()
{
    return (int)(sizeof(expedition_maps) / sizeof(expedition_maps[0]));
}

int width(int map)
{
    return expedition_maps[map].width;
}

int height(int map)
{
    return expedition_maps[map].height;
}

unsigned char terrain(int map, int x, int y)
{
    const ExpeditionMap &m = expedition_maps[map];
    if (x < 0 || y < 0 || x >= m.width || y >= m.height) {
        return WALL;
    }
    return m.cells[y * m.width + x];
}

#if RETRO_GRAPHICS
const unsigned char *picture(int map, int id)
{
    return expedition_maps[map].pixels[id];
}
#endif

} // namespace atlas
} // namespace expedition
