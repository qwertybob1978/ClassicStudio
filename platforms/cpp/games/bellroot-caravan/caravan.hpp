#ifndef CMS_CPP_BELLROOT_CARAVAN_HPP
#define CMS_CPP_BELLROOT_CARAVAN_HPP

/* The rules of Bellroot Caravan: a party of three on the road, turn-based fights, errands. */

#include "expedition.hpp"

namespace bellroot
{

const int PARTY_SIZE = 3;
const int MAP_LIMIT = 4;
const int CELL_LIMIT = 96;

/* The names and tables of the assets. */
const char *hero_name(int hero);
const char *enemy_name(int foe);

class Caravan : public expedition::Outcome
{
  public:
    void start();
    /** True when the picture changed. */
    bool step(unsigned input, unsigned second);

    int map() const
    {
        return map_;
    }
    int x() const
    {
        return x_;
    }
    int y() const
    {
        return y_;
    }
    /** The enemy fought, or -1 on the road. */
    int foe() const
    {
        return foe_;
    }
    int foe_health() const
    {
        return foe_health_;
    }
    int health(int hero) const
    {
        return health_[hero];
    }
    int active() const
    {
        return active_;
    }
    int charges() const
    {
        return skill_;
    }
    int level() const
    {
        return level_;
    }
    int experience() const
    {
        return experience_;
    }
    int coins() const
    {
        return coins_;
    }
    int tonics() const
    {
        return tonics_;
    }
    int quest() const
    {
        return quest_;
    }
    int kills() const
    {
        return kills_;
    }
    bool cleared(int x, int y) const;
    const char *notice() const
    {
        return notice_;
    }

  private:
    void heal_party();
    void enemy_attack();
    void next_active();
    void finish_battle();
    void fight(unsigned input);
    void interact(int id);
    bool walk(unsigned input);

    int health_[PARTY_SIZE];
    int experience_, level_, tonics_, coins_;
    int map_, x_, y_, last_x_, last_y_, quest_, kills_;
    int foe_, foe_health_, active_, skill_;
    unsigned char cleared_[MAP_LIMIT][CELL_LIMIT];
    unsigned short seed_;
    const char *notice_;
};

} // namespace bellroot

#endif
