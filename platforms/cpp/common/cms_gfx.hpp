#ifndef CMS_CPP_GFX_HPP
#define CMS_CPP_GFX_HPP

/* The C graphics layer of the portable games (retro_gfx.h), seen from C++. The backend stays in C
 * (retro_gfx_<platform>.c), so its functions have C names. Include this before any header that
 * includes retro_gfx.h itself. */

extern "C" {
#include "retro_gfx.h"
}
#include "retro_gfx_game.h"

#endif
