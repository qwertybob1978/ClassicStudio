/* The drawing of Sunset Circuit. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_RACE
#define RETRO_GFX_LINE_CACHE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

/* The native 1-bit screen has its own inks: a black sky and road, a shaded verge, striped kerbs. */
#ifdef RETRO_GFX_MONO_ART
#define RACE_INK(colour, mono) ((unsigned char)(mono_ ? (mono) : (colour)))
#else
#define RACE_INK(colour, mono) (colour)
#endif

namespace
{

const int SKY_TOP = 16;
const int PLAYER_X = 116;
const int PLAYER_Y = 168;
const int RIVAL_CAR = 10;

const unsigned char SKY[7] = {RETRO_BLUE, RETRO_BLUE, RETRO_PURPLE, RETRO_PURPLE,
                              RETRO_PINK, RETRO_PINK, RETRO_PINK};

#ifndef RACE_REDUCED
/* Fills the part of [x0, x1) that is on the screen. */
void span(short x0, short x1, short y, short height, unsigned char color)
{
    if (x0 < 0) {
        x0 = 0;
    }
    if (x1 > 256) {
        x1 = 256;
    }
    if (x1 > x0 && height > 0) {
        retro_gfx_fill(x0, y, (short)(x1 - x0), height, color);
    }
}
#endif

/* One thing of a kind, its size picked from the line k, with its base at (x, y). */
void sprite_at(int slot, short x, short y, int k, int kind, int livery)
{
    int id, w, h;
    if (kind == RIVAL_CAR) {
        if (k >= 70) {
            id = livery ? RACE_RIVAL_B_L_0 : RACE_RIVAL_A_L_0;
            w = 3;
            h = 2;
        } else if (k >= 36) {
            id = livery ? RACE_RIVAL_B_M_0 : RACE_RIVAL_A_M_0;
            w = 2;
            h = 1;
        } else {
            id = livery ? RACE_RIVAL_B_S : RACE_RIVAL_A_S;
            w = 1;
            h = 1;
        }
    } else if (kind == race::SIGN) {
#ifndef RACE_REDUCED
        if (k >= 64) {
            id = RACE_SIGN_L_0;
            w = 2;
            h = 2;
        } else
#endif
            if (k >= 30) {
            id = RACE_SIGN_M_0;
            w = 2;
            h = 1;
        } else {
            id = RACE_SIGN_S;
            w = 1;
            h = 1;
        }
    } else if (kind == race::BOARD) {
        if (k >= 64) {
            id = RACE_BOARD_L_0;
            w = 3;
            h = 2;
        } else if (k >= 30) {
            id = RACE_BOARD_M_0;
            w = 2;
            h = 1;
        } else {
            id = RACE_BOARD_S;
            w = 1;
            h = 1;
        }
    } else {
#ifndef RACE_REDUCED
        if (k >= 64) {
            id = RACE_PALM_L_0;
            w = 2;
            h = 3;
        } else
#endif
            if (k >= 30) {
            id = RACE_PALM_M_0;
            w = 2;
            h = 2;
        } else {
            id = RACE_PALM_S;
            w = 1;
            h = 1;
        }
    }
    x = (short)(x - w * 4);
    y = (short)(y - h * 8);
#ifdef RACE_REDUCED
    /* Hardware sprites are not clipped to the screen. */
    if (x < 0 || x + w * 8 > 256) {
        retro_gfx_sprite((unsigned char)slot, 0, 0, 255);
        return;
    }
#endif
    retro_gfx_sprite_ex((unsigned char)slot, x, y, (unsigned char)id, (unsigned char)w,
                        (unsigned char)h);
}

/* Appends v in decimal, right aligned in width characters (0 = as many as needed). */
char *number(char *p, unsigned v, int width)
{
    char digits[6];
    int n = 0;
    do {
        digits[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (width > n) {
        *p++ = ' ';
        --width;
    }
    while (n) {
        *p++ = digits[--n];
    }
    return p;
}

char *append(char *p, const char *s)
{
    while (*s) {
        *p++ = *s++;
    }
    return p;
}

} // namespace

namespace race
{

bool View::open(const char *title)
{
    unsigned char i;
    mono_ = 0;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < RACE_ART_COUNT; ++i) {
        art_define(i, art_race[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
    mono_ = (unsigned char)retro_gfx_mono_active();
#endif
    return true;
}

/* The sky near the horizon and the setting sun: redrawn every frame in the full edition, because a
 * hill can cover it. */
void View::draw_horizon()
{
    short y, w, dy;
    retro_gfx_fill(0, 72, 256, 16, RACE_INK(RETRO_YELLOW, RETRO_BLACK));
    for (y = 68; y < HORIZON; ++y) {
        dy = (short)(HORIZON - y);
        for (w = 0; (w + 1) * (w + 1) + dy * dy < 20 * 20; ++w) {
        }
        retro_gfx_fill((short)(176 - w), y, (short)(2 * w), 1, RETRO_WHITE);
    }
}

void View::draw_all()
{
    int row;
    retro_gfx_clear(RETRO_BLACK);
    for (row = 0; row < 7; ++row) {
        retro_gfx_fill(0, (short)(SKY_TOP + row * 8), 256, 8, RACE_INK(SKY[row], RETRO_BLACK));
    }
    draw_horizon();
    retro_gfx_fill(0, HORIZON, 256, LINES, RETRO_GREEN);
#ifdef RACE_REDUCED
    memset(shown_, 0, sizeof shown_);
    memset(signature_, 0, sizeof signature_);
#endif
    memset(last_, 0, sizeof last_);
    gfx_line(0, 0, 16, RETRO_YELLOW, "SUNSET CIRCUIT");
    gfx_line(0, 1, 3, RETRO_LIGHT_GREY, "SPD");
    gfx_line(7, 1, 4, RETRO_LIGHT_GREY, "TIME");
    gfx_line(15, 1, 3, RETRO_LIGHT_GREY, "LAP");
    gfx_line(24, 1, 3, RETRO_LIGHT_GREY, "POS");
}

#ifndef RACE_REDUCED
void View::draw_road(const World &world)
{
    int j;
    draw_horizon();
    retro_gfx_fill(0, HORIZON, 256, 14, RETRO_GREEN);
    for (j = 0; j < BANDS; ++j) {
        const Slice &slice = world.slice(j);
        short top, height, half, cx, rw, lw;
        unsigned char grass, rumble, tarmac;
        if (slice.parity & 2) {
            continue;
        }
        top = slice.top;
        height = (short)(slice.bottom - top);
        if (height <= 0) {
            continue;
        }
        half = slice.half_width;
        cx = slice.center;
        rw = (short)(half / 7 + 1);
        grass = (slice.parity & 1) ? RACE_INK(RETRO_LIGHT_GREEN, RETRO_GREEN)
                                   : RACE_INK(RETRO_GREEN, RETRO_GREEN);
        rumble = (slice.parity & 1) ? (unsigned char)RETRO_WHITE : RACE_INK(RETRO_RED, RETRO_BLACK);
        tarmac = (slice.parity & 1) ? RACE_INK(RETRO_GREY, RETRO_BLACK)
                                    : RACE_INK(RETRO_DARK_GREY, RETRO_BLACK);
        span(0, (short)(cx - half - rw), top, height, grass);
        span((short)(cx - half - rw), (short)(cx - half), top, height, rumble);
        span((short)(cx - half), (short)(cx + half), top, height, tarmac);
        span((short)(cx + half), (short)(cx + half + rw), top, height, rumble);
        span((short)(cx + half + rw), 256, top, height, grass);
        if (slice.parity & 1) {
            lw = (short)(half / 30 + 1);
            span((short)(cx - lw), (short)(cx + lw), top, height, RETRO_WHITE);
        }
    }
}
#else
/* One tile row covers one band (band 12 - row, nearest band 0). Only the rows whose road changed
 * are looked at, and only cells whose tile changed are written. */
void View::draw_road(const World &world)
{
    int r, c;
    for (r = 0; r < BANDS; ++r) {
        const Slice &slice = world.slice(BANDS - 1 - r);
        short half = slice.half_width, cx = slice.center, a, b, e, f, x;
        unsigned char par = (unsigned char)(slice.parity & 1);
        unsigned short signature = (unsigned short)(cx * 3 + half * 7 + par + 1);
        if (signature_[r] == signature) {
            continue;
        }
        signature_[r] = signature;
        /* road cells have their centre between a and b, kerbs between e and a and b and f */
        a = (short)(cx - half + 5);
        b = (short)(cx + half - 5);
        e = (short)(cx - half - 3);
        f = (short)(cx + half + 3);
        for (c = 0; c < 32; ++c) {
            unsigned char id;
            x = (short)(c * 8 + 4);
            if (x > a && x < b) {
                id = (unsigned char)((x > cx - 3 && x < cx + 3 && par ? RACE_LANE_A : RACE_ROAD_A) +
                                     par);
            } else if (x > e && x < f) {
                id = (unsigned char)(RACE_RUMBLE_A + par);
            } else {
                id = (unsigned char)(RACE_GRASS_A + par);
            }
            if (shown_[r][c] == id + 1) {
                continue;
            }
            shown_[r][c] = (unsigned char)(id + 1);
            retro_gfx_tile((unsigned char)c, (unsigned char)(11 + r), id);
        }
    }
}
#endif

void View::draw_rivals(const World &world)
{
    int n, i;
    unsigned char taken[MAX_RIVALS], shown[RIVAL_SPRITES];
    memset(taken, 0, sizeof taken);
    memset(shown, 0, sizeof shown);
    for (n = 0; n < RIVAL_SPRITES; ++n) {
        int best = -1, slot, k;
        unsigned short nearest = 0xFFFF;
        short x, y;
        for (i = 0; i < world.rivals(); ++i) {
            unsigned short d = world.distance_to(world.rival(i).pos);
            if (!taken[i] && d < nearest) {
                nearest = d;
                best = i;
            }
        }
        if (best < 0) {
            break;
        }
        taken[best] = 1;
        /* A car keeps its sprite slot, so that a hardware sprite is not redrawn when the order
         * changes. */
        slot = 1 + best % RIVAL_SPRITES;
        if (shown[slot - 1]) {
            continue;
        }
        shown[slot - 1] = 1;
        k = world.screen(nearest, percent(world.rival(best).x), x, y);
        if (k) {
            sprite_at(slot, x, y, k, RIVAL_CAR, best & 1);
        } else {
            retro_gfx_sprite((unsigned char)slot, 0, 0, 255);
        }
    }
    for (n = 0; n < RIVAL_SPRITES; ++n) {
        if (!shown[n]) {
            retro_gfx_sprite((unsigned char)(1 + n), 0, 0, 255);
        }
    }
}

void View::draw_objects(const World &world)
{
    int n, o = world.next_object();
    unsigned char shown[OBJECT_SPRITES];
    memset(shown, 0, sizeof shown);
    for (n = 0; n < OBJECT_SPRITES; ++n) {
        if (World::objects()) {
            int slot, k;
            short x, y;
            if (o >= World::objects()) {
                o = 0;
            }
            slot = 1 + RIVAL_SPRITES + o % OBJECT_SPRITES;
            k = world.screen(world.distance_to(world.object_position(o)), World::object_offset(o),
                             x, y);
            if (k) {
                sprite_at(slot, x, y, k, world.object_kind(o), 0);
            }
            shown[slot - 1 - RIVAL_SPRITES] = k ? 1 : 0;
            ++o;
        }
    }
    for (n = 0; n < OBJECT_SPRITES; ++n) {
        if (!shown[n]) {
            retro_gfx_sprite((unsigned char)(1 + RIVAL_SPRITES + n), 0, 0, 255);
        }
    }
}

void View::put(int slot, int column, int row, int width, unsigned char color, const char *text)
{
    if (strcmp(last_[slot], text) == 0) {
        return;
    }
    strcpy(last_[slot], text);
    gfx_line((unsigned char)column, (unsigned char)row, (unsigned char)width, color, text);
}

void View::draw_hud(const World &world, bool paused)
{
    char text[12];
    char *p;
    const char *message = world.message();
    unsigned laps = (unsigned)World::laps();
    unsigned lap = world.player().lap < laps ? world.player().lap + 1u : laps;
    *number(text, (unsigned)(world.player().speed >> 4), 3) = 0;
    put(0, 3, 1, 3, RETRO_WHITE, text);
    *number(text, (unsigned)world.time_left(), 3) = 0;
    put(1, 11, 1, 3, RETRO_WHITE, text);
    p = number(text, lap, 0);
    p = number(append(p, "/"), laps, 0);
    *p = 0;
    put(2, 18, 1, 5, RETRO_WHITE, text);
    p = number(text, (unsigned)world.rank(), 0);
    p = number(append(p, "/"), (unsigned)(world.rivals() + 1), 0);
    *p = 0;
    put(3, 27, 1, 5, RETRO_WHITE, text);
    if (world.outcome() > 0) {
        message = "YOU WIN! R";
    } else if (world.outcome() == -1) {
        message = "TIME UP. R";
    } else if (world.outcome() == -2) {
        message = "OUT OF PODIUM R";
    } else if (world.outcome() == -3) {
        message = "WRECKED. R";
    } else if (paused) {
        message = "PAUSED";
    } else if (world.state() == COUNTING) {
        message = world.countdown() > 70 ? "3" : world.countdown() > 35 ? "2" : "1";
    }
    put(4, 16, 0, 16, RETRO_YELLOW, message);
    put(5, 0, 23, 32, RETRO_WHITE,
        world.state() == COUNTING ? "W GAS S BRAKE A D STEER X COAST" : "");
}

void View::draw_frame(World &world, bool paused)
{
    bool show = !world.crashing() || (world.frame() & 4);
    world.project();
    draw_road(world);
    retro_gfx_sprite_ex(0, PLAYER_X, PLAYER_Y, show ? RACE_PLAYER_0 : 255, 3, 2);
    draw_rivals(world);
    draw_objects(world);
    draw_hud(world, paused);
}

} // namespace race
