/* Mars Conquest: the saved battle (mars.sav). The file holds the mission, the clock and every
 * mutable table; the terrain is constant and the occupancy map and the path field are rebuilt on
 * load. It is the file of the C game. */
#ifndef CMS_CPP_MARS_SAVE_HPP
#define CMS_CPP_MARS_SAVE_HPP

#include <stdio.h>

#include "world.hpp"

namespace mars
{

class SaveFile
{
public:
    /** The map cursor is saved with the battle. */
    static bool save(World &world, unsigned char &cursor_x, unsigned char &cursor_y);
    static bool load(World &world, unsigned char &cursor_x, unsigned char &cursor_y);

private:
    static bool transfer(void *data, unsigned int size, bool write);
    static bool tables(World &world, unsigned char &cursor_x, unsigned char &cursor_y,
                       bool write);
    static FILE *file_;
};

} // namespace mars

#endif
