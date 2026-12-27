#ifndef CMS_CPP_CRYPT_DELVE_DELVE_HPP
#define CMS_CPP_CRYPT_DELVE_DELVE_HPP

/* The rules of Crypt Delve: eight generated floors, foes, potions and the stairs down. The floors
 * come from the C generator (retro_gen.h) with the recipe of the assets (gen_crypt.h). */

extern "C" {
#include "gen_crypt.h"
}

namespace crypt
{

const int FLOORS = 8;
const int MAX_OBJECTS = 32;
const int FULL_HEALTH = 3;
const unsigned char GONE = 255; /* the type of a slain foe or a taken potion */

enum Ending { EXPLORING = -1, ESCAPED = 0, FALLEN = 1, ENDED = 2 };

class Delve
{
  public:
    /** Back to the first floor with full health. The floor is still to be generated. */
    void start();
    /** Generates the floor the hero is on; ends the game when that fails. */
    void generate_floor();
    /** True when the hero took the stairs and the next floor is still to be generated. */
    bool wants_floor() const
    {
        return next_floor_;
    }
    void step(int key, bool quit);

    bool foe_beside() const
    {
        return enemy_near() >= 0;
    }
    int items_left() const;

    unsigned char cell(int x, int y) const
    {
        return cells_[y * gen_crypt_WIDTH + x];
    }
    int object_count() const
    {
        return object_count_;
    }
    const RetroGenObject &object(int index) const
    {
        return objects_[index];
    }
    /** The hero's cell, counted along the rows. */
    int hero() const
    {
        return hero_;
    }
    int floor_number() const
    {
        return floor_;
    }
    int health() const
    {
        return health_;
    }
    unsigned turns() const
    {
        return turns_;
    }
    Ending ending() const
    {
        return ending_;
    }

  private:
    int enemy_near() const;
    void walk(int x, int y);

    unsigned char cells_[gen_crypt_WIDTH * gen_crypt_HEIGHT];
    RetroGenObject objects_[MAX_OBJECTS];
    int object_count_, hero_, floor_, health_;
    unsigned turns_;
    Ending ending_;
    bool next_floor_;
};

} // namespace crypt

#endif
