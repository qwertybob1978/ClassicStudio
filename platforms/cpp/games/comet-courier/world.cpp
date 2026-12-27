/* The rules of Comet Courier. */
#include "world.hpp"

#include <string.h>

#include "comet_data.h"

namespace
{

const int MAX_FALL = 96;

int sign(int v)
{
    return v > 0 ? 1 : v < 0 ? -1 : 0;
}

} // namespace

namespace comet
{

bool World::taken(int column, int row) const
{
    unsigned i = (unsigned)row * WIDTH + column;
    return ((s_.taken[i >> 3] >> (i & 7)) & 1) != 0;
}

void World::take(int column, int row)
{
    unsigned i = (unsigned)row * WIDTH + column;
    s_.taken[i >> 3] = (unsigned char)(s_.taken[i >> 3] | (1 << (i & 7)));
    s_.dirty = true;
}

/* Collected items and opened doors are air, start and enemy marks are air, and the world edge to
 * the left, right and above is solid stone. Below the map is open air. The last row repeats
 * downwards. */
char World::cell(int column, int row) const
{
    char c;
    if (column < 0 || column >= WIDTH || row < 0) {
        return '#';
    }
    if (row >= HEIGHT) {
        return ' ';
    }
    if (row >= LEVEL_COUNT) {
        row = LEVEL_COUNT - 1;
    }
    c = level[row].row[column];
    if (c == 'c' || c == 'd' || c == 't' || c == 'P' || c == 0) {
        return ' ';
    }
    if ((c == 'L' || c == 'K' || c == '$' || c == 'A' || c == '+') && taken(column, row)) {
        return ' ';
    }
    return c;
}

bool World::solid(int column, int row) const
{
    char c = cell(column, row);
    return c == '#' || c == '=' || c == 'L' || c == 'S';
}

/* True when the courier's box (x+1..x+6 by y..y+15) at this position touches a solid tile. */
bool World::blocked(int x, int y) const
{
    int column, row, last_column = (x + 6) >> 3, last_row = (y + 15) >> 3;
    for (column = (x + 1) >> 3; column <= last_column; ++column) {
        for (row = y >> 3; row <= last_row; ++row) {
            if (solid(column, row)) {
                return true;
            }
        }
    }
    return false;
}

void World::camera()
{
    int sx = s_.courier.x - s_.camera_x * 8, sy = s_.courier.y - s_.camera_y * 8;
    if (sx > 152 && s_.camera_x < WIDTH - VIEW_WIDTH) {
        ++s_.camera_x;
        s_.dirty = true;
    } else if (sx < 88 && s_.camera_x > 0) {
        --s_.camera_x;
        s_.dirty = true;
    }
    if (sy > 104 && s_.camera_y < HEIGHT - VIEW_HEIGHT) {
        ++s_.camera_y;
        s_.dirty = true;
    } else if (sy < 40 && s_.camera_y > 0) {
        --s_.camera_y;
        s_.dirty = true;
    }
}

void World::respawn()
{
    int i;
    Courier &courier = s_.courier;
    courier.x = s_.start_x;
    courier.y = s_.start_y;
    courier.vy = 0;
    s_.vsub = 0;
    courier.move = 0;
    s_.boosted = false;
    courier.on_ground = false;
    courier.hp = tuning[0].hp;
    s_.invulnerable = 90;
    s_.ready = 40;
    memset(s_.shots, 0, sizeof s_.shots);
    for (i = 0; i < 80; ++i) {
        camera();
    }
}

void World::reset()
{
    int x, y;
    memset(&s_, 0, sizeof s_);
    s_.courier.face = 1;
    for (y = 0; y < LEVEL_COUNT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            char c = level[y].row[x];
            if (c == '$') {
                ++s_.courier.gems_total;
            } else if (c == 'P') {
                s_.start_x = (short)(x * 8);
                s_.start_y = (unsigned char)(y * 8 - 8);
            } else if ((c == 'c' || c == 'd' || c == 't') && s_.foe_count < FOES) {
                Foe &foe = s_.foes[s_.foe_count++];
                foe.kind = (unsigned char)(c == 'c' ? CRAWLER : c == 'd' ? DRONE : TURRET);
                foe.x = (short)(x * 8);
                foe.y = (unsigned char)(y * 8);
                foe.hp = foes[foe.kind].hp;
                foe.direction = (signed char)(foe.kind == CRAWLER ? -1 : 1);
                foe.cool = 60;
            }
        }
    }
    s_.courier.lives = tuning[0].lives;
    s_.courier.ammo = tuning[0].start_ammo;
    respawn();
}

void World::lose_life()
{
    if (s_.courier.lives) {
        --s_.courier.lives;
    }
    if (s_.courier.lives == 0) {
        s_.outcome = -1;
    } else {
        respawn();
    }
}

void World::hurt()
{
    if (s_.invulnerable || s_.outcome) {
        return;
    }
    if (s_.courier.hp) {
        --s_.courier.hp;
    }
    if (s_.courier.hp == 0) {
        lose_life();
        return;
    }
    s_.invulnerable = tuning[0].invuln;
    s_.courier.vy = -40;
    s_.vsub = 0;
    s_.courier.on_ground = false;
}

void World::pickup(int column, int row)
{
    Courier &courier = s_.courier;
    char c = cell(column, row);
    if (c == '$') {
        ++courier.gems;
        s_.score = (unsigned short)(s_.score + 50);
    } else if (c == 'K') {
        courier.has_key = true;
        s_.score = (unsigned short)(s_.score + 100);
    } else if (c == 'A') {
        courier.ammo = (unsigned char)(courier.ammo + tuning[0].ammo_pickup);
        if (courier.ammo > tuning[0].max_ammo) {
            courier.ammo = tuning[0].max_ammo;
        }
        s_.score = (unsigned short)(s_.score + 10);
    } else if (c == '+') {
        if (courier.hp < tuning[0].hp) {
            ++courier.hp;
        } else {
            s_.score = (unsigned short)(s_.score + 25);
        }
    } else if (c == 'F') {
        if (taken(column, row)) {
            return;
        }
        s_.start_x = (short)(column * 8);
        s_.start_y = (unsigned char)(row * 8 - 8);
    } else if (c == 'X') {
        s_.outcome = (signed char)(courier.gems == courier.gems_total ? 2 : 1);
        s_.score =
            (unsigned short)(s_.score + 500 + courier.lives * 100 + (s_.outcome == 2 ? 1000 : 0));
        return;
    } else {
        return;
    }
    take(column, row);
}

/* One pixel sideways when the way is free; a locked door opens for the keycard. */
void World::step_x(int direction)
{
    int x = s_.courier.x + direction, edge, row;
    if (!blocked(x, s_.courier.y)) {
        s_.courier.x = (short)x;
        return;
    }
    if (!s_.courier.has_key) {
        return;
    }
    edge = (direction > 0 ? x + 6 : x + 1) >> 3;
    for (row = 0; row < LEVEL_COUNT; ++row) {
        if (cell(edge, row) != 'L') {
            continue;
        }
        /* the door is a column of L tiles: open all of it (the first uses up the key) */
        for (row = 0; row < LEVEL_COUNT; ++row) {
            if (level[row].row[edge] == 'L') {
                take(edge, row);
            }
        }
        s_.courier.has_key = false;
        s_.score = (unsigned short)(s_.score + 100);
        return;
    }
}

void World::jumping()
{
    Courier &courier = s_.courier;
    if (s_.want_up) {
        s_.want_up = false;
        if (courier.on_ground) {
            courier.vy = (short)-tuning[0].jump_speed;
            s_.vsub = 0;
            courier.on_ground = false;
            s_.boosted = false;
        } else if (courier.vy < 0 && !s_.boosted) {
            courier.vy = (short)(courier.vy - tuning[0].boost_speed);
            s_.boosted = true;
        }
    }
    if (s_.want_down) {
        s_.want_down = false;
        if (!courier.on_ground && courier.vy < 0) {
            courier.vy = (short)(courier.vy / 2);
        } else {
            courier.move = 0;
        }
    }
}

/* Gravity, then the vertical move one pixel at a time; standing on a spring bounces. */
void World::falling()
{
    Courier &courier = s_.courier;
    bool ground = false;
    courier.vy = (short)(courier.vy + tuning[0].gravity);
    if (courier.vy > MAX_FALL) {
        courier.vy = MAX_FALL;
    }
    s_.vsub = (short)(s_.vsub + courier.vy);
    while (s_.vsub >= 16) {
        s_.vsub = (short)(s_.vsub - 16);
        if (blocked(courier.x, courier.y + 1)) {
            ground = true;
            break;
        }
        ++courier.y;
    }
    while (s_.vsub <= -16) {
        s_.vsub = (short)(s_.vsub + 16);
        if (blocked(courier.x, courier.y - 1)) {
            courier.vy = 0;
            s_.vsub = 0;
            break;
        }
        --courier.y;
    }
    if (!ground) {
        ground = courier.vy >= 0 && blocked(courier.x, courier.y + 1);
    }
    courier.on_ground = ground;
    if (ground) {
        s_.vsub = 0;
        s_.boosted = false;
        if (cell((courier.x + 1) >> 3, (courier.y + 16) >> 3) == 'S' ||
            cell((courier.x + 6) >> 3, (courier.y + 16) >> 3) == 'S') {
            courier.vy = (short)-tuning[0].spring_speed;
            courier.on_ground = false;
        } else {
            courier.vy = 0;
        }
    }
}

/* Picks up what the courier overlaps; spikes hurt through the feet. */
void World::touching()
{
    Courier &courier = s_.courier;
    int row, column, last_row = (courier.y + 13) >> 3;
    for (row = (courier.y + 2) >> 3; row <= last_row; ++row) {
        for (column = (courier.x + 2) >> 3; column <= (courier.x + 5) >> 3; ++column) {
            pickup(column, row);
        }
    }
    if (s_.outcome) {
        return;
    }
    if (((courier.y + 15) & 7) >= 3 && (cell((courier.x + 1) >> 3, (courier.y + 15) >> 3) == '^' ||
                                        cell((courier.x + 6) >> 3, (courier.y + 15) >> 3) == '^')) {
        hurt();
    }
}

void World::hero()
{
    int i;
    jumping();
    for (i = 0; i < tuning[0].walk_speed && s_.courier.move; ++i) {
        step_x(s_.courier.move);
    }
    falling();
    if (s_.courier.y > HEIGHT * 8) {
        lose_life();
        return;
    }
    touching();
}

void World::shoot()
{
    int i;
    Courier &courier = s_.courier;
    s_.want_fire = false;
    if (!courier.ammo || s_.fire_cool) {
        return;
    }
    for (i = 0; i < PLAYER_SHOTS; ++i) {
        Shot &shot = s_.shots[i];
        if (shot.life) {
            continue;
        }
        shot.life = 40;
        shot.dx = (signed char)(courier.face * tuning[0].shot_speed);
        shot.x = (short)(courier.face > 0 ? courier.x + 8 : courier.x - 4);
        shot.y = (unsigned char)(courier.y + 6);
        --courier.ammo;
        s_.fire_cool = tuning[0].fire_delay;
        break;
    }
}

/* Shots 0..2 are the courier's, 3..4 come from turrets. A shot moves, ends on stone and hits what
 * it meets. */
void World::shots_step()
{
    int i, e;
    if (s_.fire_cool) {
        --s_.fire_cool;
    }
    if (s_.want_fire) {
        shoot();
    }
    for (i = 0; i < SHOTS; ++i) {
        Shot &shot = s_.shots[i];
        if (!shot.life) {
            continue;
        }
        shot.x = (short)(shot.x + shot.dx);
        --shot.life;
        if (solid((shot.x + 4) >> 3, (shot.y + 4) >> 3)) {
            shot.life = 0;
        }
        if (!shot.life) {
            continue;
        }
        if (i >= PLAYER_SHOTS) {
            int dx = shot.x + 2 - s_.courier.x - 4;
            int dy = shot.y + 4 - s_.courier.y - 8;
            if (dx > -6 && dx < 6 && dy > -9 && dy < 9) {
                shot.life = 0;
                hurt();
            }
            continue;
        }
        for (e = 0; e < s_.foe_count; ++e) {
            Foe &foe = s_.foes[e];
            int dx = shot.x - foe.x;
            int dy = (int)shot.y - foe.y;
            if (!foe.hp || dx <= -6 || dx >= 6 || dy <= -6 || dy >= 6) {
                continue;
            }
            shot.life = 0;
            if (--foe.hp == 0) {
                s_.score = (unsigned short)(s_.score + foes[foe.kind].points);
            }
            break;
        }
    }
}

void World::turret(Foe &foe, int dx, int dy)
{
    int k;
    foe.direction = (signed char)(dx < 0 ? -1 : 1);
    if (foe.cool) {
        --foe.cool;
        return;
    }
    if (dx <= -120 || dx >= 120 || dy <= -28 || dy >= 28) {
        return;
    }
    for (k = PLAYER_SHOTS; k < SHOTS; ++k) {
        Shot &shot = s_.shots[k];
        if (shot.life) {
            continue;
        }
        shot.life = 120;
        shot.dx = (signed char)(foe.direction * 2);
        shot.x = (short)(foe.x + (foe.direction > 0 ? 8 : -4));
        shot.y = (unsigned char)(foe.y + 2);
        foe.cool = 70;
        break;
    }
}

void World::foes_step()
{
    int i;
    Courier &courier = s_.courier;
    for (i = 0; i < s_.foe_count; ++i) {
        Foe &foe = s_.foes[i];
        int dx = courier.x + 4 - foe.x - 4;
        int dy;
        bool stompable;
        if (!foe.hp || dx < -130 || dx > 130) {
            continue;
        }
        dy = courier.y + 8 - foe.y - 4;
        if (foe.kind == CRAWLER) {
            if (!(s_.frame & 1)) {
                int ahead = foe.direction > 0 ? foe.x + 8 : foe.x - 1;
                if (solid(ahead >> 3, (foe.y + 4) >> 3) || !solid(ahead >> 3, (foe.y + 8) >> 3)) {
                    foe.direction = (signed char)-foe.direction;
                } else {
                    foe.x = (short)(foe.x + foe.direction);
                }
            }
        } else if (foe.kind == DRONE) {
            if (!(s_.frame & 1) && dx > -96 && dx < 96 && dy > -64 && dy < 64) {
                foe.x = (short)(foe.x + sign(dx));
                foe.y = (unsigned char)(foe.y + sign(dy));
            }
        } else {
            turret(foe, dx, dy);
        }
        /* contact: stomp a crawler or a drone from above, otherwise it hurts */
        stompable = foe.kind != TURRET;
        if (dx > -7 && dx < 7 && dy < 12 && dy > (stompable && courier.vy > 0 ? -17 : -12)) {
            if (stompable && courier.vy > 0 && dy < -4) {
                foe.hp = 0;
                s_.score = (unsigned short)(s_.score + foes[foe.kind].points);
                courier.vy = -40;
                s_.vsub = 0;
                s_.boosted = false;
            } else {
                hurt();
            }
        }
    }
}

void World::tick()
{
    ++s_.frame;
    if (s_.outcome) {
        return;
    }
    if (s_.ready) {
        --s_.ready;
        return;
    }
    if (s_.invulnerable) {
        --s_.invulnerable;
    }
    hero();
    if (s_.outcome) {
        return;
    }
    shots_step();
    foes_step();
    camera();
}

} // namespace comet
