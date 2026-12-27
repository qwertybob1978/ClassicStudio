/* Breakwater Ledger on the graphics layer: icons beside the figures, progress bars for cash and
 * days, and a ship that sails along the quay as the deadline approaches. */
#if RETRO_GRAPHICS

#include <stdio.h>

#define RETRO_ART_HARBOR
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

const int SHIP_TILES = 16;

#if defined(__DOS__)
/* With a mouse the three command lines at the bottom are clickable: each hotspot stands for the key
 * printed there. */
const RetroGfxHotspot HOTSPOTS[] = {
    RETRO_GFX_HOT(0, 21, 7, 'g'),  RETRO_GFX_HOT(8, 21, 5, 'b'),  RETRO_GFX_HOT(14, 21, 6, 's'),
    RETRO_GFX_HOT(21, 21, 9, 'l'), RETRO_GFX_HOT(0, 22, 7, 'd'),  RETRO_GFX_HOT(8, 22, 6, 'v'),
    RETRO_GFX_HOT(15, 22, 6, 'f'), RETRO_GFX_HOT(22, 22, 8, 'm'), RETRO_GFX_HOT(0, 23, 11, 'u'),
    RETRO_GFX_HOT(12, 23, 2, '1'), RETRO_GFX_HOT(14, 23, 1, '2'), RETRO_GFX_HOT(16, 23, 8, '1'),
    RETRO_GFX_HOT(25, 23, 6, 'q')};
#endif

void bar(short y, unsigned long value, unsigned long limit, unsigned char color)
{
    short width = limit ? (short)(value >= limit ? 252 : (value * 252ul) / limit) : 0;
    retro_gfx_fill(2, (short)(y + 2), 252, 6, RETRO_BLACK);
    if (width > 0) {
        retro_gfx_fill(2, (short)(y + 2), width, 6, color);
    }
}

void icon_line(unsigned char row, unsigned char icon, unsigned char color, const char *text)
{
    retro_gfx_tile(0, row, icon);
    gfx_line(2, row, 30, color, text);
}

} // namespace

namespace harbor
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
#if defined(__DOS__)
    retro_gfx_mouse_hotspots(HOTSPOTS, (unsigned char)(sizeof HOTSPOTS / sizeof HOTSPOTS[0]));
#endif
    for (i = 1; i < HARBOR_ART_COUNT; ++i) {
        art_define(i, art_harbor[i]);
    }
    art_define2x(SHIP_TILES, art_harbor[HARBOR_SHIP]);
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::clear()
{
    unsigned char column;
    retro_gfx_clear(RETRO_BLACK);
    for (column = 0; column < 32; ++column) {
        retro_gfx_tile(column, 19, HARBOR_WAVE);
    }
    retro_gfx_frame(0, 120, 256, 10, RETRO_GREY);
    retro_gfx_frame(0, 132, 256, 10, RETRO_GREY);
}

void View::draw(const Session &session)
{
    char text[60];
    Voyage trip;
    const Company &company = session.company();
    int good = session.good();
    int destination = session.destination();
    int status = company.finished();
    unsigned day = company.day();
    unsigned deadline = company.deadline();
    company.forecast(destination, trip);

    gfx_line(0, 0, 32, RETRO_YELLOW, "BREAKWATER LEDGER");
    sprintf(text, "%s  DAY %u/%u", company.scenario_name(), day, deadline);
    gfx_line(0, 1, 32, RETRO_LIGHT_GREEN, text);
    sprintf(text, "%s", port_name(company.port()));
    icon_line(3, HARBOR_ANCHOR, RETRO_WHITE, text);
    sprintf(text, "CASH %ld/%lu", company.cash(), company.cash_goal());
    icon_line(4, HARBOR_COIN, RETRO_YELLOW, text);
    sprintf(text, "FUEL %u/%u  $%u PER UNIT", company.fuel(), (unsigned)TANK, company.fuel_price());
    icon_line(5, HARBOR_FUEL, RETRO_WHITE, text);
    sprintf(text, "HULL %u  HOLD %u/%u", company.hull(), company.cargo_used(), company.capacity());
    icon_line(6, HARBOR_HULL, RETRO_WHITE, text);
    sprintf(text, "%s: BUY %u SELL %u OWN %u", good_name(good), company.buy_price(good),
            company.sell_price(good), company.cargo(good));
    icon_line(8, (unsigned char)(HARBOR_GRAIN + good), RETRO_WHITE, text);
    sprintf(text, "TO %s: %uD %uF %uH $%u", port_name(destination), (unsigned)trip.days,
            (unsigned)trip.fuel, (unsigned)trip.wear, (unsigned)trip.fees);
    icon_line(10, HARBOR_ANCHOR, RETRO_LIGHT_BLUE, text);
    sprintf(text, "%s %s %u/%u +$%u", port_name(company.contract_port()),
            good_name(company.contract_good()), company.delivered(), company.contract_tons(),
            company.contract_bonus());
    icon_line(12, HARBOR_SCROLL, RETRO_WHITE, text);
    sprintf(text, "ARRIVAL %s SALE: %u", good_name(good),
            company.arrival_price(destination, good, trip.days));
    icon_line(13, HARBOR_DAY, RETRO_LIGHT_GREY, text);
    bar(120, company.cash() > 0 ? (unsigned long)company.cash() : 0ul, company.cash_goal(),
        RETRO_LIGHT_GREEN);
    bar(132, day, deadline, RETRO_YELLOW);
    retro_gfx_sprite_ex(
        0, (short)((unsigned long)(day < deadline ? day : deadline) * 232ul / deadline), 144,
        SHIP_TILES, 2, 2);
    gfx_line(0, 20, 32, RETRO_YELLOW,
             status > 0   ? "CHARTER COMPLETE!"
             : status < 0 ? "DEADLINE MISSED. 1/2 NEW GAME"
                          : session.notice());
    gfx_line(0, 21, 32, RETRO_LIGHT_GREY, "G GOODS B BUY S SELL L DELIVER");
    gfx_line(0, 22, 32, RETRO_LIGHT_GREY, "D ROUTE V SAIL F FUEL M REPAIR");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "U HOLD $180 1/2 NEW GAME Q QUIT");
}

} // namespace harbor

#endif
