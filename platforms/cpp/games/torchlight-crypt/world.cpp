/* The rules of Torchlight Crypt. The rooms are the "rooms" table of crypt.cmdata, 20 rows of 32
 * characters each, four rooms for each floor, laid out 2 x 2: # wall, o torch, G gate, k key,
 * h heart, T treasure, e slime, b bat, g ghost (it drifts through the pillars), P start. */
#include "world.hpp"

#include "crypt_data.h"

#if ROOMS_COUNT < 4 * 20 || ROOMS_COUNT % (4 * 20) != 0
#error The rooms table needs four rooms of 20 rows for each floor
#endif

namespace
{

const int FLOORS = ROOMS_COUNT / (crypt::ROOMS * crypt::HEIGHT);

/* Bits of what was taken from a room. */
const int TAKEN_KEY = 1;
const int TAKEN_HEART = 2;
const int TAKEN_GATE = 4;

int distance(int a, int b)
{
    return a < b ? b - a : a - b;
}

int toward(int from, int to)
{
    return to > from ? 1 : to < from ? -1 : 0;
}

} // namespace

namespace crypt
{

unsigned char World::random()
{
    seed_ = seed_ * 1103515245ul + 12345ul;
    return (unsigned char)(seed_ >> 16);
}

void World::load_room()
{
    int x, y, monsters = 0;
    int line = (floor_ * ROOMS + room_) * HEIGHT;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            char c = rooms[line + y].row[x];
            Cell cell = c == '#'   ? WALL
                        : c == 'o' ? TORCH
                        : c == 'G' ? GATE
                        : c == 'k' ? KEY
                        : c == 'h' ? HEART
                        : c == 'T' ? TREASURE
                                   : FLOOR;
            if ((cell == KEY && (taken_[room_] & TAKEN_KEY)) ||
                (cell == HEART && (taken_[room_] & TAKEN_HEART)) ||
                (cell == GATE && (taken_[room_] & TAKEN_GATE))) {
                cell = FLOOR;
            }
            cells_[y * WIDTH + x] = (unsigned char)cell;
            if ((c == 'e' || c == 'b' || c == 'g') && monsters < MONSTERS) {
                Monster &monster = monsters_[monsters];
                if (!(slain_[room_] & (1 << monsters))) {
                    monster.x = (short)(x * 8);
                    monster.y = (short)(y * 8);
                    monster.kind = (unsigned char)(c == 'b' ? BAT : c == 'g' ? GHOST : SLIME);
                    monster.hp = c == 'b' ? tuning[0].bat_hp
                                          : (unsigned char)(tuning[0].slime_hp + (c == 'g'));
                    monster.on = true;
                } else {
                    monster.on = false;
                }
                monster.index = (unsigned char)monsters;
                ++monsters;
            }
            if (c == 'P' && enter_) {
                x_ = (short)(x * 8);
                y_ = (short)(y * 8);
            }
        }
    }
    while (monsters < MONSTERS) {
        monsters_[monsters++].on = false;
    }
    enter_ = false;
    dirty_ = true;
}

void World::reset()
{
    int i;
    for (i = 0; i < ROOMS; ++i) {
        taken_[i] = 0;
        slain_[i] = 0;
    }
    room_ = 0;
    hp_ = tuning[0].hearts;
    key_ = 0;
    score_ = 0;
    frame_ = 0;
    hurt_ = 0;
    swing_ = false;
    attack_ = 0;
    vx_ = 0;
    vy_ = 0;
    face_x_ = 0;
    face_y_ = 1;
    outcome_ = 0;
    seed_ = 777ul;
    floor_ = 0;
    enter_ = true;
    load_room();
    frame_ = 1;
}

Cell World::cell_at(int x, int y) const
{
    if (x < 0 || y < 0 || x >= WIDTH * 8 || y >= HEIGHT * 8) {
        return WALL;
    }
    return (Cell)cells_[(y >> 3) * WIDTH + (x >> 3)];
}

bool World::solid(int x, int y) const
{
    Cell c = cell_at(x, y);
    return c == WALL || c == TORCH || c == GATE;
}

/* Collision box of an actor: the 6 x 7 pixels inside its 8 x 8 tile. */
bool World::blocked(int x, int y) const
{
    return solid(x + 1, y + 1) || solid(x + 6, y + 1) || solid(x + 1, y + 7) || solid(x + 6, y + 7);
}

/* Down the stairs under the treasure: a fresh floor, one heart back. */
void World::next_floor()
{
    int i;
    ++floor_;
    for (i = 0; i < ROOMS; ++i) {
        taken_[i] = 0;
        slain_[i] = 0;
    }
    room_ = 0;
    key_ = 0;
    vx_ = 0;
    vy_ = 0;
    if (hp_ < tuning[0].hearts) {
        ++hp_;
    }
    hurt_ = tuning[0].hurt_pause;
    enter_ = true;
    load_room();
}

/* Takes away the item under the adventurer. */
void World::clear_cell(int x, int y)
{
    cells_[(y >> 3) * WIDTH + (x >> 3)] = FLOOR;
    dirty_ = true;
}

void World::take()
{
    int px = x_ + 4, py = y_ + 4;
    Cell c = cell_at(px, py);
    if (c == KEY) {
        key_ = 1;
        taken_[room_] = (unsigned char)(taken_[room_] | TAKEN_KEY);
        clear_cell(px, py);
        score_ += 25;
    } else if (c == HEART) {
        if (hp_ < tuning[0].hearts + 2) {
            ++hp_;
        }
        taken_[room_] = (unsigned char)(taken_[room_] | TAKEN_HEART);
        clear_cell(px, py);
    } else if (c == TREASURE) {
        score_ += 1000;
        if (floor_ + 1 < FLOORS) {
            next_floor();
        } else {
            outcome_ = 1;
        }
    }
}

void World::hurt_player()
{
    if (hurt_) {
        return;
    }
    if (hp_) {
        --hp_;
    }
    if (hp_ == 0) {
        outcome_ = -1;
        return;
    }
    hurt_ = tuning[0].hurt_pause;
}

bool World::gate_ahead(int x, int y) const
{
    return cell_at(x + 1, y + 4) == GATE || cell_at(x + 6, y + 4) == GATE ||
           cell_at(x + 4, y + 1) == GATE || cell_at(x + 4, y + 7) == GATE;
}

void World::open_gate()
{
    int i;
    for (i = 0; i < WIDTH * HEIGHT; ++i) {
        if (cells_[i] == GATE) {
            cells_[i] = FLOOR;
        }
    }
    taken_[room_] = (unsigned char)(taken_[room_] | TAKEN_GATE);
    key_ = 0;
    score_ += 50;
    dirty_ = true;
}

/* Leaving through a gap in the outer wall loads the neighbouring room. */
bool World::change_room(int x, int y)
{
    if (x < 0 && (room_ & 1)) {
        --room_;
        x_ = 248;
    } else if (x > 248 && !(room_ & 1)) {
        ++room_;
        x_ = 0;
    } else if (y < 0 && room_ >= 2) {
        room_ = (unsigned char)(room_ - 2);
        y_ = 152;
    } else if (y > 152 && room_ < 2) {
        room_ = (unsigned char)(room_ + 2);
        y_ = 0;
    } else {
        return false;
    }
    load_room();
    return true;
}

void World::try_move(int dx, int dy)
{
    int x = x_ + dx, y = y_ + dy;
    /* Gate: the key opens it when you walk into it. */
    if (key_ && gate_ahead(x, y)) {
        open_gate();
    }
    if (change_room(x, y) || blocked(x, y)) {
        return;
    }
    x_ = (short)x;
    y_ = (short)y;
}

void World::wander(Monster &monster)
{
    int r = random();
    int x = monster.x, y = monster.y;
    if (monster.kind == GHOST) {
        /* Drifts straight at the adventurer every third frame, through anything. */
        if (frame_ % 3 == 0) {
            monster.x = (short)(monster.x + toward(monster.x, x_));
            monster.y = (short)(monster.y + toward(monster.y, y_));
        }
        x = monster.x;
        y = monster.y;
    } else if (monster.kind == BAT) {
        /* Flutters towards the adventurer with jitter, one pixel a frame. */
        if (r & 1) {
            x += toward(monster.x, x_);
        } else {
            y += toward(monster.y, y_);
        }
        if (r > 240) {
            x += (r & 2) ? 2 : -2;
        }
    } else if (frame_ & 1) {
        /* A slime wanders, picking a new direction now and then. */
        switch ((r >> 2) & 3) {
            case 0:
                x += 1;
                break;
            case 1:
                x -= 1;
                break;
            case 2:
                y += 1;
                break;
            default:
                y -= 1;
                break;
        }
    }
    if (!blocked(x, monster.y)) {
        monster.x = (short)x;
    }
    if (!blocked(monster.x, y)) {
        monster.y = (short)y;
    }
}

/* The blade covers the tile in front of the adventurer. */
void World::strike(Monster &monster)
{
    if (distance(monster.x, x_ + face_x_ * 8) >= 8 || distance(monster.y, y_ + face_y_ * 8) >= 8) {
        return;
    }
    if (--monster.hp == 0) {
        monster.on = false;
        slain_[room_] |= (unsigned char)(1 << monster.index);
        score_ += monster.kind == GHOST ? 80 : monster.kind ? 60 : 40;
    } else {
        monster.x = (short)(monster.x + face_x_ * 6);
        monster.y = (short)(monster.y + face_y_ * 6);
    }
    attack_ = 0;
}

void World::monsters_step()
{
    int i;
    for (i = 0; i < MONSTERS; ++i) {
        Monster &monster = monsters_[i];
        if (!monster.on) {
            continue;
        }
        wander(monster);
        if (distance(monster.x, x_) < 7 && distance(monster.y, y_) < 7) {
            hurt_player();
            if (outcome_) {
                return;
            }
        }
        if (attack_) {
            strike(monster);
        }
    }
}

void World::tick()
{
    ++frame_;
    if (outcome_) {
        return;
    }
    if (hurt_) {
        --hurt_;
    }
    if (attack_) {
        --attack_;
    }
    if (vx_ || vy_) {
        face_x_ = vx_;
        face_y_ = vy_;
        try_move(vx_, vy_);
        if (frame_ & 1) {
            try_move(vx_, vy_);
        }
        take();
    }
    if (swing_) {
        swing_ = false;
        if (!attack_) {
            attack_ = tuning[0].sword_frames;
        }
    }
    if (outcome_) {
        return;
    }
    monsters_step();
}

} // namespace crypt
