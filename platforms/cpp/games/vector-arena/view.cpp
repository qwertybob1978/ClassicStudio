/* The drawing of Vector Arena. */
#include "cms_gfx.hpp"
#include "cms_mesh.hpp"
extern "C" {
#include "mesh_asteroid.h"
#include "mesh_ship.h"
}

#include "view.hpp"

namespace arena
{

void draw(const Arena &arena)
{
    int i;
    char hud[] = "Wave 0  Lives 0  Score 0000";
    short focal = mesh_ship_camera.focal;
    retro_gfx_clear(0);
    for (i = 0; i < 29; ++i) {
        retro_gfx_fill((short)((i * 71) & 255), (short)((i * 53) % 192), 1, 1, 12);
    }
    retro_mesh_set_camera(&mesh_ship_camera);
    retro_mesh_draw(&mesh_ship, (short)((arena.ship_x() - 128) * 640L / focal),
                    (short)((96 - arena.ship_y()) * 640L / focal), 640, 64, 0,
                    (unsigned char)(0 - arena.heading()), RETRO_MESH_WIRE);
    for (i = 0; i < ROCKS; ++i) {
        const Rock &rock = arena.rock(i);
        if (rock.live) {
            retro_mesh_draw(&mesh_asteroid, (short)((rock.x - 128) * 590L / focal),
                            (short)((96 - rock.y) * 590L / focal), 590, rock.spin,
                            (unsigned char)(rock.spin / 2), 0, RETRO_MESH_WIRE);
        }
    }
    if (arena.shot_ticks()) {
        retro_gfx_fill(arena.shot_x(), arena.shot_y(), 2, 2, 7);
    }
    hud[5] = (char)('0' + arena.wave());
    hud[14] = (char)('0' + arena.lives());
    hud[23] = (char)('0' + arena.score() / 1000 % 10);
    hud[24] = (char)('0' + arena.score() / 100 % 10);
    /* The score and message lines are bars of their own: ships and rocks pass under them. */
    retro_gfx_fill(0, 0, 256, 8, 0);
    retro_gfx_text(0, 0, 1, hud);
    if (arena.paused() || arena.ending() >= 0) {
        retro_gfx_fill(0, 184, 256, 8, 0);
        retro_gfx_text(10, 23, 1,
                       arena.ending() == CLEARED     ? "Arena cleared"
                       : arena.ending() == SHIP_LOST ? "Ship lost"
                       : arena.ending() == QUIT      ? "Sortie ended"
                                                     : "Paused");
    }
}

} // namespace arena
