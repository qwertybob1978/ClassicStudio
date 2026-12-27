/* What the two flight games share on the screen: the C helpers of flight_common.h (number text,
 * centred and padded lines, the frame pace) seen from C++. flight_present() is used by main.cpp
 * only, after game_sound.h, so that the tune advances with the frames. */
#ifndef CMS_CPP_FLIGHT_HPP
#define CMS_CPP_FLIGHT_HPP

#include <string.h>

/* Before cms_gfx.hpp: retro_gfx_game.h turns the text calls of retro_game.h into macros. */
extern "C" {
#include "retro_game.h"
}
#include "cms_gfx.hpp"

extern "C" {
#include "flight_common.h"
}

#endif
