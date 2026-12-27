#ifndef CMS_CPP_PONG_DUEL_VIEW_HPP
#define CMS_CPP_PONG_DUEL_VIEW_HPP

#include "match.hpp"

namespace pong
{

/** Draws the court, the score and the message line. The caller shows the frame. */
void draw(const Match &match);

} // namespace pong

#endif
