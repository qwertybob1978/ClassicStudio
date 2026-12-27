#ifndef CMS_CPP_CRYPT_DELVE_VIEW_HPP
#define CMS_CPP_CRYPT_DELVE_VIEW_HPP

#include "delve.hpp"

namespace crypt
{

/** Draws the status line, the floor and the message line. The caller shows the frame. */
void draw(const Delve &delve);
/** Draws the notice shown while a floor is made. The caller shows the frame. */
void draw_generating();

} // namespace crypt

#endif
