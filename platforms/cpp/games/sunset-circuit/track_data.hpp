#ifndef CMS_CPP_RACE_TRACK_DATA_HPP
#define CMS_CPP_RACE_TRACK_DATA_HPP

/* The tables of race.cmdata and of the track, and the constants that world.cpp and road.cpp share.
 */

#include <string.h>

#include "race_data.h"
#include "race_track.h"

#include "world.hpp"

#if TRK_SLICES > 4095
#error The racing engine handles laps up to 4095 slices
#endif

namespace race
{

const int ZK = 3328;
const int DRAW_DISTANCE = 554;
const unsigned short LAP_LENGTH = (unsigned short)(TRK_SLICES * 16u);

inline unsigned short segment_length(int segment)
{
    return (unsigned short)(trk_length[segment] * 16u);
}

inline unsigned short segment_start(int segment)
{
    unsigned short at = 0;
    int s;
    for (s = 0; s < segment; ++s) {
        at = (unsigned short)(at + segment_length(s));
    }
    return at;
}

} // namespace race

#endif
