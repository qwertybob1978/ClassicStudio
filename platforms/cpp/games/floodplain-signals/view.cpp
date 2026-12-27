/* The drawing of Floodplain Signals: the field, the cursor and the panel beside it. */
#include "view.hpp"

#include "grid.hpp"
#include "screen.hpp"

namespace screen = expedition::screen;

namespace floodplain
{

namespace
{

expedition::GridView grid;
bool placed;

void field(const Campaign &campaign)
{
    int i;
    grid.draw(campaign.scenario(), ".#^=F");
    for (i = 0; i < campaign.units(); ++i) {
        const Unit &unit = campaign.unit(i);
        if (unit.hp) {
            grid.cell(unit.x, unit.y, 8 + unit.side * 4 + unit.kind,
                      (char)((unit.side ? 'a' : 'A') + unit.kind));
        }
    }
#if RETRO_GRAPHICS
    screen::outline(grid.column(campaign.cursor_x()), grid.row(campaign.cursor_y()), grid.zoom());
#else
    grid.cell(campaign.cursor_x(), campaign.cursor_y(), 0, '*');
#endif
}

void panel(const Campaign &campaign)
{
    int at;
    screen::text(18, 3, 1, "Turn");
    screen::number(23, 3, campaign.turn());
    screen::text(18, 4, 7, scenario_flag(campaign.scenario()) ? "Reach flag" : "Rout rival");
    at = campaign.selected() >= 0 ? campaign.selected()
                                  : campaign.occupied(campaign.cursor_x(), campaign.cursor_y());
    if (at >= 0) {
        const Unit &unit = campaign.unit(at);
        screen::text(18, 6, 3, class_name(unit.kind));
        screen::text(18, 7, 1, "HP");
        screen::number(21, 7, unit.hp);
        screen::text(18, 8, 1, "Move / Reach");
        screen::number(18, 9, class_move(unit.kind));
        screen::number(25, 9, class_range(unit.kind));
    }
}

} // namespace

void draw(const Campaign &campaign)
{
    if (!placed) {
        grid.place(8, 1);
        placed = true;
    }
    screen::begin(true);
    screen::text(1, 0, 7, "Floodplain Signals");
    screen::text(1, 1, 3, scenario_name(campaign.scenario()));
    field(campaign);
    panel(campaign);
    screen::text(1, screen::row(14, 19), 1, campaign.notice());
    if (campaign.ending() == expedition::WIN) {
        screen::text(1, screen::row(15, 21), 7, "All signals restored.");
    }
    if (campaign.ending() == expedition::LOSE) {
        screen::text(1, screen::row(15, 21), 2, "The floodplain goes dark.");
    }
    if (campaign.ending() == expedition::QUIT) {
        screen::text(1, screen::row(15, 21), 1, "Command withdrawn.");
    }
    screen::end();
}

} // namespace floodplain
