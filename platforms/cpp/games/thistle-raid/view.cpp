/* Thistle Raid: the drawing. */
#include "view.hpp"

#include "flight.hpp"
#include "thistle_art.h"

/* Half the width of a ground diamond, the top of the view and the height of the instruments. */
#define HW (FLIGHT_MONO ? 16 : 8)
#define QH (HW / 2)
#define TOP 8
#define HUD_H (FLIGHT_MONO ? 48 : 24)
#define BOTTOM (FLIGHT_H - HUD_H)
#define ORIGIN_X (FLIGHT_W * 5 / 16 - thistle::MAP_WIDTH / 2 * HW)
#define ORIGIN_Y (BOTTOM * 5 / 8 + 8 - thistle::MAP_WIDTH / 2 * QH)

namespace thistle
{

namespace
{

const char *const VALLEY_NAMES[MISSIONS] = {"LOWER VALLEY", "UPPER VALLEY", "THE GORGE",
                                            "THE DAM"};
const char *const SORTIE_NAMES[MISSIONS] = {
    "SORTIE 1: THE LOWER VALLEY", "SORTIE 2: THE UPPER VALLEY", "SORTIE 3: THE GORGE",
    "SORTIE 4: THE DAM"};

void gauge(unsigned char column, unsigned char row, const char *label, long value)
{
    char line[20];
    char *at = flight_add(line, label);
    flight_add_number(at, value);
    flight_field(column, row, RETRO_WHITE, line, FLIGHT_MONO ? 12 : 8);
}

} // namespace

void View::start()
{
    camera_ = 0;
    shown_mode_ = 255;
    frame_count_ = 0;
#if !FLIGHT_MONO
    erase_count_ = 0;
#endif
    art_of_ready_ = 0;
}

#if !FLIGHT_MONO
void View::clipped(short x, short y, short w, short h, unsigned char color)
{
    if (y < TOP) {
        h = static_cast<short>(h - (TOP - y));
        y = TOP;
    }
    if (y + h > BOTTOM) {
        h = static_cast<short>(BOTTOM - y);
    }
    if (h > 0) {
        retro_gfx_fill(x, y, w, h, color);
    }
}

void View::art(unsigned char id, short x, short y)
{
    const ArtPicture *p = &art_table[id];
    const unsigned char *run = art_runs + static_cast<unsigned>(p->first) * 4;
    unsigned short n;
    if (x <= -static_cast<short>(p->w) || x >= FLIGHT_W ||
        y <= TOP - static_cast<short>(p->h) || y >= BOTTOM) {
        return;
    }
    for (n = 0; n < p->count; ++n, run += 4) {
        clipped(static_cast<short>(x + run[0]), static_cast<short>(y + run[1]), run[2], 1, run[3]);
    }
    if (erase_count_ < ERASE_MAX) {
        erase_[erase_count_][0] = x;
        erase_[erase_count_][1] = y;
        erase_[erase_count_][2] = p->w;
        erase_[erase_count_][3] = p->h;
        ++erase_count_;
    }
}
#else
void View::art(unsigned char id, short x, short y)
{
    const ArtPicture *p = &art_table[id];
    flight_mono_blit(x, y, p->wbytes, p->h, art_image + p->first, art_mask + p->first);
}
#endif

short View::screen_x(long along, short across) const
{
    return static_cast<short>(ORIGIN_X + ((along - camera_) + across) * HW / 16);
}

short View::screen_y(long along, short across) const
{
    return static_cast<short>(ORIGIN_Y + (across - (along - camera_)) * QH / 16);
}

/* The distance ahead of the camera, across the wrap of the valley. */
long View::relative(long along) const
{
    return wrap(along - camera_ + LENGTH / 2) - LENGTH / 2 + camera_;
}

/* Drawn every frame, so the sums stay in 16 bits and cells outside the view are not looked at. */
void View::ground(const Raid &raid)
{
    int first = static_cast<int>(camera_ / 16) - 14, i, j, row, ahead, x, y;
    if (!art_of_ready_) {
        for (i = 0; i < 128; ++i) {
            art_of_[i] = -1;
        }
        for (i = 0; i < 128; ++i) {
            if ((row = Raid::kind_of(static_cast<char>(i))) >= 0) {
                art_of_[i] = static_cast<signed char>(kinds[row].art);
            }
        }
        art_of_ready_ = 1;
    }
    for (i = first + (FLIGHT_W / HW) + 20; i >= first; --i) {
        ahead = static_cast<int>(static_cast<long>(i) * 16 + 8 - camera_);
        x = ORIGIN_X + (ahead + 8) * HW / 16 - HW;
        y = ORIGIN_Y + (8 - ahead) * QH / 16;
        for (j = 0; j < MAP_WIDTH; ++j, x += HW, y += QH) {
            char c;
            unsigned char id;
            if (x >= FLIGHT_W || y > BOTTOM + 2 * HW) {
                break;
            }
            if (x <= -2 * HW || y < TOP - QH) {
                continue;
            }
            c = raid.cell(i, j);
            if (c == '.' || art_of_[c & 127] < 0) {
                continue;
            }
            id = static_cast<unsigned char>(art_of_[c & 127]);
            if (c == '~' &&
                ((static_cast<unsigned>(frame_count_) >> 3) + static_cast<unsigned>(i + j)) & 1) {
                id = ART_water2;
            }
            /* Flat ground is centred on its cell; tall things stand on it. */
            art(id, static_cast<short>(x), static_cast<short>(y + QH - art_table[id].h));
        }
    }
}

void View::plane(const Raid &raid)
{
    short x = screen_x(raid.along(), raid.across()), y = screen_y(raid.along(), raid.across());
    short lift = static_cast<short>(raid.altitude() * (FLIGHT_MONO ? 2 : 1));
    unsigned char id = raid.bank() ? ART_plane_bank : ART_plane;
    if (raid.mode() != MODE_PLAY) {
        return;
    }
    if (raid.altitude()) {
        art(ART_shadow, static_cast<short>(x - HW), static_cast<short>(y - QH));
    }
    if (!raid.hit_flash() || (frame_count_ & 1)) {
        art(id, static_cast<short>(x - HW * 3 / 2), static_cast<short>(y - lift - HW * 2 + QH));
    }
}

void View::weapons(const Raid &raid)
{
    const int scale = FLIGHT_MONO ? 2 : 1;
    int k;
    long along;
    for (k = 0; k < BOMBS; ++k) {
        const Drop &b = raid.bomb(k);
        if (b.live) {
            along = relative(b.along);
            art(ART_bomb, static_cast<short>(screen_x(along, b.across) - HW / 2),
                static_cast<short>(screen_y(along, b.across) - b.height * scale - QH));
        }
    }
    for (k = 0; k < SHOTS; ++k) {
        const Drop &s = raid.shot(k);
        if (s.live) {
            along = relative(s.along);
            art(ART_round, static_cast<short>(screen_x(along, s.across) - HW / 2),
                static_cast<short>(screen_y(along, s.across) - s.height * scale - QH));
        }
    }
    for (k = 0; k < SHELLS; ++k) {
        const Drop &s = raid.shell(k);
        if (s.live && s.life <= 4) {
            along = relative(s.along);
            art(ART_flak, static_cast<short>(screen_x(along, s.across) - HW),
                static_cast<short>(screen_y(along, s.across) - s.height * scale - HW));
        }
    }
    for (k = 0; k < BLASTS; ++k) {
        const Drop &b = raid.blast(k);
        if (b.live) {
            along = relative(b.along);
            art(ART_boom, static_cast<short>(screen_x(along, b.across) - HW),
                static_cast<short>(screen_y(along, b.across) - HW - QH));
        }
    }
}

void View::hud(const Raid &raid)
{
    /* The first text row wholly below the view; the 1-bit screens leave a blank line between the
     * rows. */
    unsigned char row = static_cast<unsigned char>((BOTTOM + (FLIGHT_MONO ? 8 : 7)) / 8);
    unsigned char gap = FLIGHT_MONO ? 2 : 1;
    unsigned char step = !FLIGHT_MONO ? 8 : FLIGHT_W > 600 ? 15 : 12;
    char line[24];
    char *at;
    short height = static_cast<short>(FLIGHT_MONO ? raid.altitude() * 3 : raid.altitude());
    short span = static_cast<short>(rule(RULES_ceiling) * (FLIGHT_MONO ? 3 : 1));
    gauge(0, row, "ALT ", raid.altitude());
    gauge(step, row, "SPD ", raid.speed());
    gauge(static_cast<unsigned char>(step * 2), row, "FUEL ", raid.fuel());
    gauge(FLIGHT_MONO ? static_cast<unsigned char>(step * 3) : 25, row, "ARM ", raid.armor());
    gauge(0, static_cast<unsigned char>(row + gap), "BOMB ", raid.bomb_count());
    gauge(step, static_cast<unsigned char>(row + gap), "GUN ", raid.ammunition());
    at = flight_add(line, "AIM ");
    at = flight_add_number(at, raid.done());
    at = flight_add(at, "/");
    flight_add_number(at, raid.quota());
    flight_field(static_cast<unsigned char>(step * 2), static_cast<unsigned char>(row + gap),
                 raid.done() >= raid.quota() ? RETRO_LIGHT_GREEN : RETRO_WHITE, line,
                 FLIGHT_MONO ? 12 : 8);
    gauge(FLIGHT_MONO ? static_cast<unsigned char>(step * 3) : 25,
          static_cast<unsigned char>(row + gap), "LIVES ", raid.lives());
    flight_field(0, static_cast<unsigned char>(row + 2 * gap), RETRO_YELLOW,
                 raid.message_shown() ? text[raid.message()].line : "", FLIGHT_MONO ? 40 : 30);
#if FLIGHT_MONO
    gauge(static_cast<unsigned char>(step * 4), row, "SCORE ", raid.score());
    flight_field(static_cast<unsigned char>(step * 4), static_cast<unsigned char>(row + gap),
                 RETRO_WHITE, VALLEY_NAMES[raid.mission()], 14);
    retro_gfx_fill(0, BOTTOM, FLIGHT_W, 1, RETRO_WHITE);
#else
    /* The score stands in the top line, clear of the messages. */
    gauge(0, 0, "SC ", raid.score());
#endif
    /* The altitude ladder at the left edge. */
    retro_gfx_fill(0, TOP, 6, static_cast<short>(BOTTOM - TOP), RETRO_BLACK);
    retro_gfx_fill(1, static_cast<short>(BOTTOM - 2 - span), 4, 1, RETRO_WHITE);
    retro_gfx_fill(2, static_cast<short>(BOTTOM - 2 - height), 2,
                   static_cast<short>(height + 1), RETRO_WHITE);
}

void View::flight_page(const Raid &raid)
{
    camera_ = raid.along();
    ++frame_count_;
#if FLIGHT_MONO
    retro_gfx_fill(0, TOP, FLIGHT_W, static_cast<short>(BOTTOM - TOP), RETRO_BLACK);
#else
    {
        unsigned char i;
        if (shown_mode_ != MODE_PLAY) {
            retro_gfx_clear(RETRO_BLACK);
            retro_gfx_fill(0, TOP, FLIGHT_W, static_cast<short>(BOTTOM - TOP), RETRO_GREEN);
            erase_count_ = 0;
        }
        for (i = 0; i < erase_count_; ++i) {
            clipped(erase_[i][0], erase_[i][1], erase_[i][2], erase_[i][3], RETRO_GREEN);
        }
        erase_count_ = 0;
    }
#endif
    if (shown_mode_ != MODE_PLAY) {
#if FLIGHT_MONO
        retro_gfx_clear(RETRO_BLACK);
#endif
        flight_center(0, RETRO_YELLOW, "THISTLE RAID");
    }
    ground(raid);
    plane(raid);
    weapons(raid);
    hud(raid);
}

void View::text_page(const Raid &raid)
{
    char line[40];
    char *at;
    unsigned char middle = FLIGHT_ROWS / 2;
    if (shown_mode_ == raid.mode()) {
        return;
    }
    retro_gfx_clear(RETRO_BLACK);
    flight_center(2, RETRO_YELLOW, "THISTLE RAID");
    if (raid.mode() == MODE_TITLE) {
        flight_center(4, RETRO_WHITE, text[TEXT_tagline].line);
        art(ART_plane, FLIGHT_W / 2 - HW * 3 / 2, static_cast<short>(middle * 8 - HW * 4));
        art(ART_depot, FLIGHT_W / 2 + HW * 2, static_cast<short>(middle * 8 - HW * 3));
        art(ART_hangar, FLIGHT_W / 2 - HW * 5, static_cast<short>(middle * 8 - HW));
        flight_center(static_cast<unsigned char>(FLIGHT_ROWS - 10), RETRO_CYAN,
                      "A D STEER   W S CLIMB DIVE");
        flight_center(static_cast<unsigned char>(FLIGHT_ROWS - 8), RETRO_CYAN, "R F THROTTLE");
        flight_center(static_cast<unsigned char>(FLIGHT_ROWS - 6), RETRO_CYAN,
                      "SPACE GUNS  E BOMB  Q QUIT");
        flight_center(static_cast<unsigned char>(FLIGHT_ROWS - 3), RETRO_LIGHT_GREEN,
                      text[TEXT_start].line);
    } else {
        flight_center(middle - 5, RETRO_WHITE, SORTIE_NAMES[raid.mission()]);
        flight_center(middle - 2, RETRO_WHITE, text[TEXT_brief_one + raid.mission()].line);
        at = flight_add(line, "DESTROY ");
        at = flight_add_number(at, raid.quota());
        flight_add(at, " TARGETS AND LAND");
        flight_center(middle, RETRO_ORANGE, line);
        flight_center(middle + 3, RETRO_CYAN, "R TO ROLL, W TO LIFT OFF");
        flight_center(middle + 7, RETRO_LIGHT_GREEN, text[TEXT_start].line);
    }
}

void View::draw(const Raid &raid)
{
    if (raid.mode() == MODE_PLAY) {
        flight_page(raid);
    } else {
        text_page(raid);
    }
    shown_mode_ = static_cast<unsigned char>(raid.mode());
}

} // namespace thistle
