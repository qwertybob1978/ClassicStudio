#ifndef CMS_CPP_PINBALL_TABLE_DATA_HPP
#define CMS_CPP_PINBALL_TABLE_DATA_HPP

/* The table of pinball.cmdata and the constants that world.cpp and physics.cpp share. */

#include "pinball_data.h"

namespace pinball
{

/* segment kinds (segs.kind) */
const int SEGMENT_SLING_LEFT = 2;
const int SEGMENT_SLING_RIGHT = 3;
const int SEGMENT_TARGET = 4;
const int SEGMENT_GATE = 5;
/* lane kinds (lanes.kind) */
const int LANE_TOP = 0;
const int LANE_ORBIT = 1;

const long MAX_SPEED = 2816L;
const int DRAIN_Y = 568;

} // namespace pinball

#endif
