/* Mars Conquest: saving and loading. */
#include "save.hpp"

#include <string.h>

namespace mars
{

namespace
{

enum { MAGIC = 0x4D53, VERSION = 2 };

} // namespace

FILE *SaveFile::file_;

bool SaveFile::transfer(void *data, unsigned int size, bool write)
{
    return (write ? fwrite(data, 1, size, file_) : fread(data, 1, size, file_)) == size;
}

bool SaveFile::tables(World &w, unsigned char &cursor_x, unsigned char &cursor_y, bool write)
{
    return transfer(w.actors_, sizeof(w.actors_), write) &&
           transfer(w.sides_, sizeof(w.sides_), write) &&
           transfer(w.ore_, sizeof(w.ore_), write) && transfer(w.fog_, sizeof(w.fog_), write) &&
           transfer(w.selection_, sizeof(w.selection_), write) &&
           transfer(w.groups_, sizeof(w.groups_), write) &&
           transfer(&w.ticks_, sizeof(w.ticks_), write) &&
           transfer(&w.due_, sizeof(w.due_), write) &&
           transfer(&w.enemy_goal_, sizeof(w.enemy_goal_), write) &&
           transfer(&w.rng_, sizeof(w.rng_), write) &&
           transfer(&w.decision_, sizeof(w.decision_), write) &&
           transfer(&w.wave_, sizeof(w.wave_), write) &&
           transfer(&w.call_, sizeof(w.call_), write) &&
           transfer(&w.threat_, sizeof(w.threat_), write) &&
           transfer(w.heads_, sizeof(w.heads_), write) &&
           transfer(&cursor_x, sizeof(cursor_x), write) &&
           transfer(&cursor_y, sizeof(cursor_y), write);
}

/* The mission is stored first, so that a load can pick the map. */
bool SaveFile::save(World &world, unsigned char &cursor_x, unsigned char &cursor_y)
{
    unsigned short head[3];
    bool ok;
    head[0] = MAGIC;
    head[1] = static_cast<unsigned short>((VERSION << 8) | world.mission_);
    head[2] = static_cast<unsigned short>(MARS_CAP * 256U + MARS_SIZE);
    file_ = fopen("mars.sav", "wb");
    if (!file_) {
        return false;
    }
    ok = transfer(head, sizeof(head), true) && tables(world, cursor_x, cursor_y, true);
    fclose(file_);
    return ok;
}

bool SaveFile::load(World &world, unsigned char &cursor_x, unsigned char &cursor_y)
{
    unsigned short head[3];
    bool ok;
    file_ = fopen("mars.sav", "rb");
    if (!file_) {
        return false;
    }
    ok = transfer(head, sizeof(head), false) && head[0] == MAGIC && (head[1] >> 8) == VERSION &&
         (head[1] & 255) < MARS_MISSIONS &&
         head[2] == static_cast<unsigned short>(MARS_CAP * 256U + MARS_SIZE);
    if (ok) {
        world.reset(static_cast<unsigned char>(head[1] & 255));
        ok = tables(world, cursor_x, cursor_y, false);
        if (!ok) {
            world.reset(static_cast<unsigned char>(head[1] & 255));
        }
    }
    fclose(file_);
    if (!ok) {
        return false;
    }
    world.occupy_all();
    world.forget_routes();
    world.event_ = EVENT_NONE;
    world.end_ = -1;
    return true;
}

} // namespace mars
