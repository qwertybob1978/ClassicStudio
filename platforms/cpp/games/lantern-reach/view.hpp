/* Lantern Reach: the screens. The same code draws the colour editions on the 256 x 192 canvas and
 * the native 1-bit editions at 720 x 348 (Hercules) or 512 x 342 (Macintosh); only the sizes of
 * flight_edition.h differ. */
#ifndef CMS_CPP_LANTERN_VIEW_HPP
#define CMS_CPP_LANTERN_VIEW_HPP

#include "flight_edition.h"
#include "reach.hpp"
#include "cms_mesh.hpp"

namespace lantern
{

enum { ERASE_MAX = BODIES + 2, STARS = 90 };

/** Draws the title page, the port, the chart or the flight. The caller shows the frame. */
class View
{
public:
    void start();
    void draw(const Reach &game);

private:
    void set_camera(short width, short height);
    void draw_body(const RetroMesh &mesh, short x, short y, short z, unsigned char ax,
                   unsigned char ay, unsigned char az);
    void erase_bodies();
    void stars(const Reach &game);
    void hud(const Reach &game);
    void flight_page(const Reach &game);
    void title_page();
    void dock_page(const Reach &game);
    void chart_page(const Reach &game);

    RetroMeshCamera camera_;
    short erase_[ERASE_MAX][4], star_x_[STARS], star_y_[STARS];
    long chart_key_;
    unsigned char erase_count_, shown_mode_, title_spin_;
};

} // namespace lantern

#endif
