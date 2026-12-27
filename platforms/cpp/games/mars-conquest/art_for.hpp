/* Mars Conquest: which picture a map cell shows. Included by the one drawing file of an edition
 * (colour.cpp or mono.cpp), after mars_art.h. */
#ifndef CMS_CPP_MARS_ART_FOR_HPP
#define CMS_CPP_MARS_ART_FOR_HPP

namespace mars
{

unsigned char Console::art_for(unsigned int cell) const
{
    const World &w = *world_;
    unsigned char tile, actor, offset;
    if (!w.explored(cell)) {
        return 0;
    }
    actor = static_cast<unsigned char>(w.occupant(cell) & 127);
    if (actor) {
        const Actor &a = w.actor(actor - 1);
        const MarsStat &st = mars_stats[a.type];
        offset = 0;
        if (st.structure) {
            offset = static_cast<unsigned char>((w.cell_y(cell) - a.y) * st.w + w.cell_x(cell) -
                                                a.x);
        }
        if (!st.structure && st.members > 1 && a.hp * 3U < st.hp) {
            return MARS_ART_HEADING_EAGLE;
        }
        if (a.hp < st.hp / 3 && dust_ == 1) {
            return MARS_ART_EFFECT_SMOKE;
        }
        return static_cast<unsigned char>(mars_stamp[a.type][a.team] + offset);
    }
    if (w.beacon_at(cell)) {
        return MARS_ART_HEADING_EAGLE;
    }
    tile = w.tile(cell);
    return static_cast<unsigned char>(tile == 7 ? MARS_ART_DUST + dust_ : tile);
}

} // namespace mars

#endif
