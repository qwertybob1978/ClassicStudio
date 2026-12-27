#ifndef CMS_CPP_HCM_SCREEN_HPP
#define CMS_CPP_HCM_SCREEN_HPP

/* The lines, side panel, meter and pictures of HCM, per edition. */

#include "view.hpp"

namespace hcm
{

enum Tone { INK, ACCENT, MUTED };

namespace screen
{

void clear();
/** A line of the page; pages with a picture start below it. */
void line(const Museum &museum, int row, Tone tone, const char *text);
/** A line of the panel beside the picture (graphics only). */
void side(int row, Tone tone, const char *text);
/** The meter of the minutes left (graphics only). */
void bar(int value, int total);
/** Places 0 to 6, the title, the computers and the media (see hcm_art.h). */
void picture(int id);
/** The picture numbers of the title, the first computer and the first medium. */
int title_picture();
int machine_picture();
int medium_picture();

} // namespace screen
} // namespace hcm

#endif
