/*
 * Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
 * Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
 */

/* Static data 631 bytes / 131072 bytes on dos-x86. 5 vertices, 9 edges; recommended 256 lines per frame. */
#include "mesh_ship.h"
static const signed short ship_v[][3] = {
    { 0, 0, 84 },
    { -48, -12, -48 },
    { 48, -12, -48 },
    { 0, 27, -35 },
    { 0, -18, -38 },
};
static const unsigned char ship_e[][3] = {
    { 0, 3, 1 },
    { 3, 1, 1 },
    { 1, 0, 1 },
    { 0, 2, 1 },
    { 2, 3, 1 },
    { 1, 4, 1 },
    { 4, 0, 1 },
    { 4, 2, 1 },
    { 2, 1, 1 },
};
static const unsigned char ship_f[30] = {
    0x03, 0x03, 0x00, 0x03, 0x01, 0x03, 0x03, 0x00, 0x02, 0x03, 0x03, 0x03, 0x00, 0x01, 0x04, 0x03,
    0x03, 0x00, 0x04, 0x02, 0x03, 0x03, 0x01, 0x03, 0x02, 0x03, 0x03, 0x01, 0x02, 0x04,
};
const RetroMesh mesh_ship = { 5, 9, 6, ship_v, ship_e, ship_f };
const RetroMeshCamera mesh_ship_camera = { 256, 192, 128, 16, 4000 };
const RetroMeshInstance mesh_ship_scene[] = {
    { 0, 0, 0, 0, 0, 0, 0 },
};
