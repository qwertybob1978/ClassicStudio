/* Lantern Reach: the drawing. */
#include "view.hpp"

#include <stdlib.h>
#include <string.h>

#include "flight.hpp"

extern "C" {
#include "mesh_raider.h"
#include "mesh_lancer.h"
#include "mesh_lamp.h"
#include "mesh_pod.h"
#include "mesh_rock.h"
#include "mesh_skiff.h"
}

#define HUD_ROWS (FLIGHT_MONO ? 8 : 5)
#define VIEW_H (FLIGHT_H - HUD_ROWS * 8)
#define HUD_ROW (VIEW_H / 8)
#define STRIP_W (FLIGHT_MONO ? 224 : 96)
/* Lines of text in the HUD: the 1-bit screens have room for a blank line between them and start
 * below the rule. */
#define HUD_LINE(n) static_cast<unsigned char>(HUD_ROW + (FLIGHT_MONO ? 1 + 2 * (n) : (n)))
/* The message band at the top; the stars and ships never show in it. */
#define BAND_H 10
#define STRIP_X ((FLIGHT_W - STRIP_W) / 2)

#define CHART_CELL_W (FLIGHT_MONO ? 24 : 14)
#define CHART_CELL_H (FLIGHT_MONO ? 24 : 12)
#define CHART_X ((FLIGHT_W - CHART_LEVEL_WIDTH * CHART_CELL_W) / 2)
#define CHART_Y (FLIGHT_MONO ? 40 : 24)

namespace lantern
{

namespace
{

/* The compass strip: bearing left to right (the ends are behind), the gauge at its side shows above
 * and below. */
void strip_mark(const Sight &at, unsigned char color, unsigned char tall)
{
    long side = labs(at.x), depth = labs(at.z), up = labs(at.y);
    long bearing = side + depth ? side * 256 / (side + depth) : 0;
    long climb = up + depth ? at.y * 256 / (up + depth) : 0;
    short mx, gy;
    if (at.z < 0) {
        bearing = 512 - bearing;
    }
    if (at.x < 0) {
        bearing = -bearing;
    }
    mx = static_cast<short>(STRIP_X + STRIP_W / 2 + bearing * (STRIP_W / 2 - 3) / 512);
    gy = static_cast<short>(VIEW_H + 16 - climb * 12 / 256);
    retro_gfx_fill(static_cast<short>(mx - 1), static_cast<short>(VIEW_H + 10 - tall), 3,
                   static_cast<short>(tall * 2 + 2), color);
    retro_gfx_fill(static_cast<short>(STRIP_X + STRIP_W + 6), static_cast<short>(gy - 1),
                   static_cast<short>(tall > 2 ? 5 : 3), 2, color);
}

} // namespace

void View::start()
{
    int i;
    for (i = 0; i < STARS; ++i) {
        star_x_[i] = 0;
        star_y_[i] = 0;
    }
    chart_key_ = -1;
    erase_count_ = 0;
    shown_mode_ = 255;
    title_spin_ = 0;
}

void View::set_camera(short width, short height)
{
    camera_.width = width;
    camera_.height = height;
    camera_.focal =
        static_cast<short>(static_cast<long>(mesh_skiff_camera.focal) * width / 256);
    camera_.near_z = mesh_skiff_camera.near_z;
    camera_.far_z = mesh_skiff_camera.far_z;
    retro_mesh_set_camera(&camera_);
}

/* Draws a wireframe and remembers its screen box, so the next frame erases only that. */
void View::draw_body(const RetroMesh &mesh, short x, short y, short z, unsigned char ax,
                     unsigned char ay, unsigned char az)
{
    unsigned short i;
    short sx, sy, left = 32767, top = 32767, right = -32767, bottom = -32767;
    for (i = 0; i < mesh.vertices; ++i) {
        if (!retro_mesh_project(mesh.v[i], x, y, z, ax, ay, az, &sx, &sy)) {
            left = 0;
            top = 0;
            right = camera_.width;
            bottom = camera_.height;
            break;
        }
        if (sx < left) {
            left = sx;
        }
        if (sx > right) {
            right = sx;
        }
        if (sy < top) {
            top = sy;
        }
        if (sy > bottom) {
            bottom = sy;
        }
    }
    retro_mesh_draw(&mesh, x, y, z, ax, ay, az, RETRO_MESH_WIRE);
    if (left < 0) {
        left = 0;
    }
    if (top < 0) {
        top = 0;
    }
    if (right >= camera_.width) {
        right = static_cast<short>(camera_.width - 1);
    }
    if (bottom >= camera_.height) {
        bottom = static_cast<short>(camera_.height - 1);
    }
    if (erase_count_ < ERASE_MAX && left <= right && top <= bottom) {
        erase_[erase_count_][0] = left;
        erase_[erase_count_][1] = top;
        erase_[erase_count_][2] = static_cast<short>(right - left + 1);
        erase_[erase_count_][3] = static_cast<short>(bottom - top + 1);
        ++erase_count_;
    }
}

void View::erase_bodies()
{
    unsigned char i;
    for (i = 0; i < erase_count_; ++i) {
        retro_gfx_fill(erase_[i][0], erase_[i][1], erase_[i][2], erase_[i][3], RETRO_BLACK);
    }
    erase_count_ = 0;
}

void View::stars(const Reach &game)
{
    unsigned char i, count = FLIGHT_MONO ? STARS : 36;
    short x, y;
    short shift_x = static_cast<short>(static_cast<unsigned short>(game.yaw()) *
                                       (FLIGHT_MONO ? 14 : 5));
    short shift_y = static_cast<short>(static_cast<signed char>(game.pitch()) *
                                       (FLIGHT_MONO ? 12 : 4));
    for (i = 0; i < count; ++i) {
        x = static_cast<short>(static_cast<unsigned short>(i * 211u + i * i * 17u + 4096u -
                                                           static_cast<unsigned short>(shift_x)) %
                               FLIGHT_W);
        y = static_cast<short>(BAND_H + static_cast<unsigned short>(
                                            i * 97u + 4096u +
                                            static_cast<unsigned short>(shift_y)) %
                                            (VIEW_H - BAND_H - 2));
        if (x != star_x_[i] || y != star_y_[i]) {
            retro_gfx_fill(star_x_[i], star_y_[i], 1, 1, RETRO_BLACK);
        }
        retro_gfx_fill(x, y, 1, 1, RETRO_LIGHT_GREY);
        star_x_[i] = x;
        star_y_[i] = y;
    }
}

void View::hud(const Reach &game)
{
    char line[48];
    char *at;
    int i;
    retro_gfx_fill(STRIP_X - 2, VIEW_H + 1, STRIP_W + 18, 30, RETRO_BLACK);
    retro_gfx_frame(STRIP_X, VIEW_H + 2, STRIP_W, 18, RETRO_LIGHT_BLUE);
    retro_gfx_fill(STRIP_X + STRIP_W / 2, VIEW_H + 2, 1, 4, RETRO_LIGHT_BLUE);
    retro_gfx_frame(STRIP_X + STRIP_W + 4, VIEW_H + 2, 9, 29, RETRO_LIGHT_BLUE);
    for (i = 0; i < BODIES; ++i) {
        const Body &b = game.body(i);
        if (b.kind == BODY_NONE || b.kind == BODY_ROCK) {
            continue;
        }
        strip_mark(game.seen(b),
                   static_cast<unsigned char>(b.kind == BODY_POD ? RETRO_YELLOW : RETRO_RED),
                   static_cast<unsigned char>(b.kind == BODY_POD ? 1 : 3));
    }
    strip_mark(game.beacon(), RETRO_WHITE, 6);
    at = flight_add(line, "HULL ");
    flight_add_number(at, game.hull());
    flight_field(0, HUD_LINE(0),
                 static_cast<unsigned char>(game.hurt() ? RETRO_RED : RETRO_GREEN), line, 8);
    at = flight_add(line, "SPD ");
    flight_add_number(at, game.speed());
    flight_field(0, HUD_LINE(1), RETRO_CYAN, line, 8);
    flight_field(0, HUD_LINE(2), RETRO_ORANGE, "LASER", 6);
#if FLIGHT_MONO
    i = (HUD_ROW + 7) * 8 - 2; /* between the last line of text and the bottom rule */
#else
    i = (HUD_ROW + 3) * 8 + 1;
#endif
    retro_gfx_fill(0, static_cast<short>(i), 48, 6, RETRO_BLACK);
    retro_gfx_frame(0, static_cast<short>(i), 48, 6, RETRO_ORANGE);
    retro_gfx_fill(1, static_cast<short>(i + 1), static_cast<short>(game.heat() * 46 / 100), 4,
                   RETRO_ORANGE);
    at = flight_add(line, "CR ");
    flight_add_number(at, game.credits());
    flight_field(FLIGHT_COLS - 8, HUD_LINE(0), RETRO_YELLOW, line, 8);
    at = flight_add(line, "KM ");
    flight_add_number(at, reach(game.beacon()) / 100);
    flight_field(FLIGHT_COLS - 8, HUD_LINE(1), RETRO_WHITE, line, 8);
    at = flight_add(line, "HOLD ");
    flight_add_number(at, game.cargo_used());
    flight_field(FLIGHT_COLS - 8, HUD_LINE(2), RETRO_LIGHT_GREEN, line, 8);
    at = flight_add(line, "TO ");
    flight_add(at, ports[game.dest()].name);
    flight_field((FLIGHT_COLS - 18) / 2, HUD_ROW + 4, RETRO_WHITE, line, 18);
#if FLIGHT_MONO
    flight_center(HUD_ROW + 6, RETRO_WHITE, "BEARING TO LANTERN");
    retro_gfx_fill(0, VIEW_H, FLIGHT_W, 1, RETRO_WHITE);
    retro_gfx_fill(0, FLIGHT_H - 2, FLIGHT_W, 1, RETRO_WHITE);
#endif
}

void View::flight_page(const Reach &game)
{
    int i;
    Sight at;
    short cx = FLIGHT_W / 2, cy = VIEW_H / 2;
    if (shown_mode_ != MODE_FLIGHT) {
        retro_gfx_clear(RETRO_BLACK);
        erase_count_ = 0;
    }
    erase_bodies();
    /* The sight and the laser beams of the last frame. */
    retro_gfx_line(8, VIEW_H - 1, cx, cy, RETRO_BLACK);
    retro_gfx_line(FLIGHT_W - 8, VIEW_H - 1, cx, cy, RETRO_BLACK);
    stars(game);
    set_camera(FLIGHT_W, VIEW_H);
    at = game.beacon();
    if (at.z > camera_.near_z && at.z < camera_.far_z && reach(at) < 30000) {
        draw_body(mesh_lamp, static_cast<short>(at.x), static_cast<short>(at.y),
                  static_cast<short>(at.z), 0,
                  static_cast<unsigned char>(title_spin_ - game.yaw()), 0);
    }
    for (i = 0; i < BODIES; ++i) {
        const Body &b = game.body(i);
        const RetroMesh *mesh;
        short x, y, z;
        if (b.kind == BODY_NONE) {
            continue;
        }
        at = game.seen(b);
        if (at.z <= camera_.near_z || at.z >= 12000 || reach(at) > 30000) {
            continue;
        }
        x = static_cast<short>(at.x);
        y = static_cast<short>(at.y);
        z = static_cast<short>(at.z);
        mesh = b.kind == BODY_RAIDER   ? &mesh_raider
               : b.kind == BODY_LANCER ? &mesh_lancer
               : b.kind == BODY_POD    ? &mesh_pod
                                       : &mesh_rock;
        if (b.kind == BODY_POD || b.kind == BODY_ROCK) {
            draw_body(*mesh, x, y, z, b.spin, static_cast<unsigned char>(b.spin / 2), 0);
        } else { /* raiders show their nose, rocking a little */
            draw_body(*mesh, x, y, z,
                      static_cast<unsigned char>(retro_mesh_sine[b.spin] / 24),
                      static_cast<unsigned char>(
                          128 + retro_mesh_sine[static_cast<unsigned char>(b.spin * 2)] / 20),
                      static_cast<unsigned char>(retro_mesh_sine[b.spin] / 16));
        }
    }
    ++title_spin_;
    retro_gfx_fill(cx - 12, cy, 6, 1, RETRO_GREEN);
    retro_gfx_fill(cx + 7, cy, 6, 1, RETRO_GREEN);
    retro_gfx_fill(cx, cy - 10, 1, 5, RETRO_GREEN);
    retro_gfx_fill(cx, cy + 6, 1, 5, RETRO_GREEN);
    if (game.flash()) {
        retro_gfx_line(8, VIEW_H - 1, cx, cy, RETRO_LIGHT_GREEN);
        retro_gfx_line(FLIGHT_W - 8, VIEW_H - 1, cx, cy, RETRO_LIGHT_GREEN);
    }
    retro_gfx_fill(0, 0, FLIGHT_W, BAND_H, RETRO_BLACK);
    flight_field((FLIGHT_COLS - 28) / 2, 0,
                 static_cast<unsigned char>(game.hurt() ? RETRO_RED : RETRO_WHITE),
                 game.message_shown() ? text[game.message()].line : "", 28);
    hud(game);
}

void View::title_page()
{
    if (shown_mode_ != MODE_TITLE) {
        retro_gfx_clear(RETRO_BLACK);
        erase_count_ = 0;
        flight_center(1, RETRO_YELLOW, "LANTERN REACH");
        flight_center(3, RETRO_WHITE, text[TEXT_tagline].line);
        flight_center(FLIGHT_ROWS - 6, RETRO_CYAN, "A D TURN   W S PITCH");
        flight_center(FLIGHT_ROWS - 4, RETRO_CYAN, "R F SPEED  SPACE FIRE");
        flight_center(FLIGHT_ROWS - 2, RETRO_LIGHT_GREEN, text[TEXT_start].line);
    }
    erase_bodies();
    set_camera(FLIGHT_W, FLIGHT_H);
    draw_body(mesh_skiff, 0, -10, 330, 16, title_spin_, 0);
    ++title_spin_;
}

void View::dock_page(const Reach &game)
{
    char line[48];
    char *at;
    /* On the 1-bit screens the text keeps to the left and the skiff turns beside it. */
    unsigned char g;
    unsigned char left = static_cast<unsigned char>(FLIGHT_MONO ? 4 : (FLIGHT_COLS - 30) / 2);
    unsigned char top = static_cast<unsigned char>(FLIGHT_MONO ? 4 : 1);
    unsigned char gap = static_cast<unsigned char>(FLIGHT_MONO ? 2 : 1);
    if (shown_mode_ != MODE_DOCK) {
        retro_gfx_clear(RETRO_BLACK);
    }
    flight_field(static_cast<unsigned char>(left + (FLIGHT_MONO ? 2 : 10)), top, RETRO_YELLOW,
                 ports[game.port()].name, 16);
    flight_field(left, static_cast<unsigned char>(top + 2), RETRO_CYAN, "  CARGO    PRICE  HELD",
                 30);
    for (g = 0; g < GOODS; ++g) {
        at = flight_add(line, g == game.cursor() ? "> " : "  ");
        at = flight_add(at, goods[g].name);
        while (at < line + 11) {
            at = flight_add(at, " ");
        }
        at = flight_add_number(at, game.price(game.port(), g));
        while (at < line + 18) {
            at = flight_add(at, " ");
        }
        flight_add_number(at, game.cargo(g));
        flight_field(left, static_cast<unsigned char>(top + 4 + g * 2),
                     static_cast<unsigned char>(g == game.cursor() ? RETRO_WHITE
                                                                   : RETRO_LIGHT_GREY),
                     line, 30);
    }
    at = flight_add(line, "CREDITS ");
    at = flight_add_number(at, game.credits());
    at = flight_add(at, " OF ");
    flight_add_number(at, rule(RULES_goal_credits));
    flight_field(left, static_cast<unsigned char>(top + 13), RETRO_YELLOW, line, 30);
    at = flight_add(line, "HULL ");
    at = flight_add_number(at, game.hull());
    at = flight_add(at, "  HOLD ");
    at = flight_add_number(at, game.cargo_used());
    at = flight_add(at, "/");
    flight_add_number(at, rule(RULES_cargo));
    flight_field(left, static_cast<unsigned char>(top + 13 + gap), RETRO_GREEN, line, 30);
    flight_field(left, static_cast<unsigned char>(top + 14 + 2 * gap), RETRO_CYAN,
                 "W S PICK  D BUY  A SELL", 30);
    at = flight_add(line, "R REPAIR 10 FOR ");
    flight_add_number(at, rule(RULES_repair_price));
    flight_field(left, static_cast<unsigned char>(top + 14 + 3 * gap), RETRO_CYAN, line, 30);
    flight_field(left, static_cast<unsigned char>(top + 14 + 4 * gap), RETRO_CYAN,
                 "SPACE CHART  Q QUIT", 30);
    flight_field(left, static_cast<unsigned char>(top + 14 + 6 * gap), RETRO_LIGHT_GREEN,
                 game.message_shown() ? text[game.message()].line : "", 30);
#if FLIGHT_MONO
    erase_bodies();
    set_camera(FLIGHT_W, FLIGHT_H);
    draw_body(mesh_skiff,
              static_cast<short>(330L * ((FLIGHT_W + 272) / 2 - FLIGHT_W / 2) / camera_.focal), 0,
              330, 20, title_spin_, 0);
    title_spin_ = static_cast<unsigned char>(title_spin_ + 3);
#endif
}

void View::chart_page(const Reach &game)
{
    char line[48];
    char *at;
    unsigned char p, x, y, hx, hy;
    retro_gfx_clear(RETRO_BLACK);
    flight_center(1, RETRO_YELLOW, "CHART OF THE REACH");
    retro_gfx_frame(CHART_X - 4, CHART_Y - 4, CHART_LEVEL_WIDTH * CHART_CELL_W + 8,
                    CHART_LEVEL_HEIGHT * CHART_CELL_H + 8, RETRO_LIGHT_BLUE);
    Reach::chart_place(game.port(), hx, hy);
    Reach::chart_place(game.dest(), x, y);
    retro_gfx_line(static_cast<short>(CHART_X + hx * CHART_CELL_W + 4),
                   static_cast<short>(CHART_Y + hy * CHART_CELL_H + 4),
                   static_cast<short>(CHART_X + x * CHART_CELL_W + 4),
                   static_cast<short>(CHART_Y + y * CHART_CELL_H + 4), RETRO_DARK_GREY);
    for (p = 0; p < PORTS_COUNT; ++p) {
        short px, py;
        Reach::chart_place(p, x, y);
        px = static_cast<short>(CHART_X + x * CHART_CELL_W);
        py = static_cast<short>(CHART_Y + y * CHART_CELL_H);
        retro_gfx_fill(static_cast<short>(px + 2), static_cast<short>(py + 2), 5, 5,
                       static_cast<unsigned char>(p == game.port()   ? RETRO_GREEN
                                                  : p == game.dest() ? RETRO_WHITE
                                                                     : RETRO_CYAN));
        if (p == game.dest()) {
            retro_gfx_frame(static_cast<short>(px - 2), static_cast<short>(py - 2), 13, 13,
                            RETRO_WHITE);
        }
#if FLIGHT_MONO
        { /* the name stays inside the frame of the chart */
            short column = static_cast<short>(px / 8);
            short last = static_cast<short>(
                (CHART_X + CHART_LEVEL_WIDTH * CHART_CELL_W) / 8 - strlen(ports[p].name));
            retro_gfx_text(static_cast<unsigned char>(column < last ? column : last),
                           static_cast<unsigned char>(py / 8 + 2), RETRO_WHITE, ports[p].name);
        }
#endif
    }
    at = flight_add(line, "FROM ");
    at = flight_add(at, ports[game.port()].name);
#if FLIGHT_MONO
    at = flight_add(at, "   TO ");
    flight_add(at, ports[game.dest()].name);
    flight_center(FLIGHT_ROWS - 6, RETRO_WHITE, line);
#else
    flight_center(FLIGHT_ROWS - 6, RETRO_GREEN, line);
    at = flight_add(line, "TO ");
    flight_add(at, ports[game.dest()].name);
    flight_center(FLIGHT_ROWS - 5, RETRO_WHITE, line);
#endif
    at = flight_add(line, "RAIDERS ");
    at = flight_add_number(at, ports[game.dest()].danger);
    at = flight_add(at, "  RANGE ");
    flight_add_number(at, Reach::chart_distance(game.port(), game.dest()));
    flight_center(FLIGHT_ROWS - 4, RETRO_ORANGE, line);
    flight_center(FLIGHT_ROWS - 2, RETRO_CYAN, "A D CHOOSE  SPACE LAUNCH  S BACK");
}

void View::draw(const Reach &game)
{
    if (game.mode() == MODE_TITLE) {
        title_page();
    } else if (game.mode() == MODE_DOCK) {
        dock_page(game);
    } else if (game.mode() == MODE_CHART) {
        if (shown_mode_ != MODE_CHART || chart_key_ != game.dest()) {
            chart_page(game);
            chart_key_ = game.dest();
        }
    } else {
        flight_page(game);
    }
    shown_mode_ = static_cast<unsigned char>(game.mode());
}

} // namespace lantern
