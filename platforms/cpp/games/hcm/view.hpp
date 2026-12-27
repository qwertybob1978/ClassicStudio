#ifndef CMS_CPP_HCM_VIEW_HPP
#define CMS_CPP_HCM_VIEW_HPP

#include "museum.hpp"

#include "hcm_config.h"

/* The graphics edition has pictures, a side panel and a meter; the others are text. */
#if defined(RETRO_GRAPHICS) && !defined(HCM_TEXT)
#define CMS_HCM_PICTURES 1
#endif

namespace hcm
{

/** Draws the page the visitor is on. The caller shows the frame. */
void draw(const Museum &museum);

} // namespace hcm

#endif
