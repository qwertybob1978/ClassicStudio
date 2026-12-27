/* Ridgefall: the rules. */
#include "ridge.hpp"

namespace ridge
{

namespace
{

/* Distance in cells: the longer side plus half the shorter. */
int distance_between(unsigned short ax, unsigned short ay, unsigned short bx, unsigned short by)
{
    int dx = static_cast<short>(ax - bx), dy = static_cast<short>(ay - by);
    if (dx < 0) {
        dx = -(dx + 1);
    }
    if (dy < 0) {
        dy = -(dy + 1);
    }
    return (dx > dy ? (dx >> 1) + (dy >> 2) : (dy >> 1) + (dx >> 2)) >> 7;
}

unsigned short moved(unsigned short from, int by)
{
    return static_cast<unsigned short>(from + by);
}

bool is_enemy(const Thing &t)
{
    return t.type == OBJECT_TARGET || t.type == OBJECT_DRONE;
}

} // namespace

unsigned int Game::random()
{
    seed_ = static_cast<unsigned short>(seed_ * 25173u + 13849u);
    return static_cast<unsigned int>(seed_ >> 4);
}

void Game::say(const char *text)
{
    message_ = text;
    message_time_ = 40;
}

void Game::start(const rt_map &map, int mission)
{
    int i;
    const unsigned short *o = ridge_objects + ridge_object_first[mission] * 3;
    int count = ridge_object_first[mission + 1] - ridge_object_first[mission];
    grenade_.live = mine_.live = 0;
    grenade_.x = grenade_.y = mine_.x = mine_.y = 0;
    message_ = 0;
    ticks_ = 0;
    things_ = angle_ = look_ = weapon_ = cooldown_ = boost_ = 0;
    targets_ = show_map_ = flash_ = hurt_ = message_time_ = 0;
    gz_ = gvz_ = gvx_ = gvy_ = 0;
    x_ = y_ = 0;
    ending_ = PLAYING;
    mission_ = mission;
    seed_ = 1234;
    health_ = ridge_tuning[0].health;
    ammo_[0] = ridge_weapons[0].ammo;
    ammo_[1] = ridge_weapons[1].ammo;
    ammo_[2] = ridge_weapons[2].ammo;
    limit_ = static_cast<long>(ridge_missions[mission].seconds) * TICK_RATE;
    for (i = 0; i < count && things_ < THINGS; ++i, o += 3) {
        unsigned short x = static_cast<unsigned short>((o[1] << 8) + 128);
        unsigned short y = static_cast<unsigned short>((o[2] << 8) + 128);
        if (o[0] == OBJECT_START) {
            x_ = x;
            y_ = y;
            continue;
        }
        Thing &t = thing_[things_++];
        t.type = static_cast<unsigned char>(o[0]);
        t.alive = 1;
        t.wait = 0;
        t.hp = 0;
        t.angle = 0;
        t.x = x;
        t.y = y;
        if (o[0] == OBJECT_TARGET) {
            t.picture = PIC_TURRET;
            t.hp = ridge_enemies[0].hp;
            ++targets_;
        } else if (o[0] == OBJECT_DRONE) {
            t.picture = PIC_DRONE;
            t.hp = ridge_enemies[1].hp;
        } else if (o[0] == OBJECT_EXTRACTION) {
            t.picture = PIC_BEACON;
        } else {
            t.picture = static_cast<unsigned char>(o[0] == OBJECT_AMMO     ? PIC_AMMO
                                                   : o[0] == OBJECT_HEALTH ? PIC_HEALTH
                                                                           : PIC_BOOST);
        }
    }
    /* Look towards the extraction point. */
    for (i = 0; i < things_; ++i) {
        if (thing_[i].type == OBJECT_EXTRACTION) {
            long dx = static_cast<short>(thing_[i].x - x_);
            long dy = static_cast<short>(thing_[i].y - y_);
            long best = -0x7FFFFFFFL;
            int a;
            for (a = 0; a < RT_ANGLES; a += 8) {
                long d = dx * rt_cos(a) + dy * rt_sin(a);
                if (d > best) {
                    best = d;
                    angle_ = a;
                }
            }
        }
    }
    static_cast<void>(map);
    say("DESTROY THE TURRETS, THEN FIND THE BEACON");
}

/* Whether no hill stands between two points. */
bool Game::sight(const rt_map &map, unsigned short ax, unsigned short ay, unsigned short bx,
                 unsigned short by) const
{
    int dx = static_cast<short>(bx - ax) / 16, dy = static_cast<short>(by - ay) / 16, i;
    int from = rt_ground(&map, ax, ay) + 10, to = rt_ground(&map, bx, by) + 8;
    for (i = 2; i < 15; ++i) {
        if (rt_ground(&map, moved(ax, dx * i), moved(ay, dy * i)) > from + (to - from) * i / 16) {
            return false;
        }
    }
    return true;
}

void Game::hit(Thing &thing, int damage)
{
    thing.hp -= damage;
    if (thing.hp > 0) {
        say("HIT");
        return;
    }
    if (thing.type == OBJECT_TARGET) {
        thing.picture = PIC_WRECK;
        thing.type = 0; /* the wreck stays */
        --targets_;
        say(targets_ ? "TURRET DESTROYED" : "ALL TURRETS DOWN - REACH THE BEACON");
    } else {
        thing.alive = 0;
        say("DRONE DOWN");
    }
}

void Game::blast(unsigned short x, unsigned short y, int weapon)
{
    int i;
    for (i = 0; i < things_; ++i) {
        Thing &t = thing_[i];
        if (t.alive && is_enemy(t) &&
            distance_between(x, y, t.x, t.y) <= ridge_weapons[weapon].blast) {
            hit(t, ridge_weapons[weapon].damage);
        }
    }
    if (distance_between(x, y, x_, y_) < ridge_weapons[weapon].blast) {
        health_ -= 15;
        hurt_ = 4;
    }
    flash_ = 3;
}

void Game::fire(const rt_map &map)
{
    int w = weapon_, i;
    if (cooldown_ || !ammo_[w] || (w == 1 && grenade_.live) || (w == 2 && mine_.live)) {
        return;
    }
    --ammo_[w];
    cooldown_ = ridge_weapons[w].cooldown;
    flash_ = 2;
    if (w == 0) {
        Thing *best = 0;
        long near_depth = static_cast<long>(ridge_weapons[0].range) << 8;
        for (i = 0; i < things_; ++i) {
            Thing &t = thing_[i];
            long rx = static_cast<short>(t.x - x_), ry = static_cast<short>(t.y - y_), depth, side;
            if (!t.alive || !is_enemy(t)) {
                continue;
            }
            depth = (rx * rt_cos(angle_) + ry * rt_sin(angle_)) >> 8;
            side = (ry * rt_cos(angle_) - rx * rt_sin(angle_)) >> 8;
            if (side < 0) {
                side = -side;
            }
            /* a little more forgiving far away */
            if (depth > 0 && depth < near_depth && side < 160 + (depth >> 5) &&
                sight(map, x_, y_, t.x, t.y)) {
                best = &t;
                near_depth = depth;
            }
        }
        if (best) {
            hit(*best, ridge_weapons[0].damage);
        }
    } else if (w == 1) {
        grenade_.live = 1;
        grenade_.x = x_;
        grenade_.y = y_;
        gz_ = (rt_ground(&map, x_, y_) + ridge_tuning[0].eye) * 16;
        gvx_ = rt_cos(angle_) / 2;
        gvy_ = rt_sin(angle_) / 2;
        gvz_ = 40 + look_;
    } else {
        mine_.live = 1;
        mine_.x = x_;
        mine_.y = y_;
        say("MINE LAID");
    }
}

void Game::move(const rt_map &map, int dx, int dy)
{
    unsigned short x = moved(x_, dx), y = moved(y_, dy);
    if (rt_walkable(&map, x_, y_, x, y_)) {
        x_ = x;
    }
    if (rt_walkable(&map, x_, y_, x_, y)) {
        y_ = y;
    }
}

void Game::enemy(const rt_map &map, Thing &thing)
{
    int kind = thing.type == OBJECT_DRONE ? 1 : 0;
    int distance = distance_between(thing.x, thing.y, x_, y_);
    if (kind == 1) {
        int speed = ridge_enemies[1].speed;
        if (distance < ridge_enemies[1].range * 2) { /* turn to the player */
            long rx = static_cast<short>(x_ - thing.x), ry = static_cast<short>(y_ - thing.y);
            long side = ry * rt_cos(thing.angle) - rx * rt_sin(thing.angle);
            thing.angle += side > 0 ? 24 : -24;
        } else if (!(random() & 31)) {
            thing.angle += static_cast<int>(random() & 511) - 256;
        }
        if (distance > 3) {
            thing.x = moved(thing.x,
                            static_cast<int>(static_cast<long>(rt_cos(thing.angle)) * speed >> 8));
            thing.y = moved(thing.y,
                            static_cast<int>(static_cast<long>(rt_sin(thing.angle)) * speed >> 8));
        }
    }
    if (thing.wait) {
        --thing.wait;
        return;
    }
    if (distance <= ridge_enemies[kind].range && sight(map, thing.x, thing.y, x_, y_)) {
        thing.wait = static_cast<unsigned char>(ridge_enemies[kind].cooldown);
        if (static_cast<int>(random() % 100) < ridge_enemies[kind].accuracy) {
            health_ -= ridge_enemies[kind].damage;
            hurt_ = 4;
        }
    }
}

void Game::walk(const rt_map &map, int keys)
{
    int turn = ridge_tuning[0].turn, speed = ridge_tuning[0].speed; /* 8.8 cells a tick */
    int fx, fy;
    if (keys & KEY_LEFT) {
        angle_ -= turn;
    }
    if (keys & KEY_RIGHT) {
        angle_ += turn;
    }
    angle_ &= RT_ANGLES - 1;
    if ((keys & KEY_LOOK_UP) && look_ < 60) {
        look_ += 6;
    }
    if ((keys & KEY_LOOK_DOWN) && look_ > -60) {
        look_ -= 6;
    }
    if (map.height[((static_cast<unsigned>(y_ >> 8) & static_cast<unsigned>(map.size - 1)) *
                    static_cast<unsigned>(map.size)) +
                   (static_cast<unsigned>(x_ >> 8) & static_cast<unsigned>(map.size - 1))] <
        map.water) {
        speed /= 2; /* wading */
    }
    if (boost_) {
        speed += speed / 2;
    }
    fx = static_cast<int>(static_cast<long>(rt_cos(angle_)) * speed >> 8);
    fy = static_cast<int>(static_cast<long>(rt_sin(angle_)) * speed >> 8);
    if (keys & KEY_FORWARD) {
        move(map, fx, fy);
    }
    if (keys & KEY_BACK) {
        move(map, -fx, -fy);
    }
    if (keys & KEY_STRAFE_LEFT) {
        move(map, fy, -fx);
    }
    if (keys & KEY_STRAFE_RIGHT) {
        move(map, -fy, fx);
    }
}

/* What the player does by walking onto a thing. */
void Game::collect(Thing &thing)
{
    if (distance_between(thing.x, thing.y, x_, y_) > 1) {
        return;
    }
    if (thing.type == OBJECT_AMMO) {
        ammo_[0] += 20;
        ammo_[1] += 3;
        ammo_[2] += 1;
        thing.alive = 0;
        say("AMMUNITION");
    } else if (thing.type == OBJECT_HEALTH) {
        if (health_ >= ridge_tuning[0].health) {
            return;
        }
        health_ += 40;
        if (health_ > ridge_tuning[0].health) {
            health_ = ridge_tuning[0].health;
        }
        thing.alive = 0;
        say("HEALTH");
    } else if (thing.type == OBJECT_BOOST) {
        boost_ = 20 * TICK_RATE;
        thing.alive = 0;
        say("BOOST");
    } else if (thing.type == OBJECT_EXTRACTION) {
        if (!targets_) {
            ending_ = WIN;
        } else if (!message_time_) {
            say("THE BEACON WAITS FOR THE TURRETS");
        }
    }
}

void Game::tick(const rt_map &map, int keys)
{
    int i;
    if (ending_ != PLAYING) {
        return;
    }
    ++ticks_;
    if (cooldown_) {
        --cooldown_;
    }
    if (flash_) {
        --flash_;
    }
    if (hurt_) {
        --hurt_;
    }
    if (message_time_) {
        --message_time_;
    }
    if (boost_) {
        --boost_;
    }
    if (keys & KEY_WEAPON1) {
        weapon_ = 0;
    }
    if (keys & KEY_WEAPON2) {
        weapon_ = 1;
    }
    if (keys & KEY_WEAPON3) {
        weapon_ = 2;
    }
    show_map_ = (keys & KEY_MAP) != 0;
    walk(map, keys);
    if (keys & KEY_FIRE) {
        fire(map);
    }

    if (grenade_.live) {
        grenade_.x = moved(grenade_.x, gvx_);
        grenade_.y = moved(grenade_.y, gvy_);
        gz_ += gvz_;
        gvz_ -= 8;
        if (gz_ <= rt_ground(&map, grenade_.x, grenade_.y) * 16) {
            grenade_.live = 0;
            blast(grenade_.x, grenade_.y, 1);
        }
    }
    for (i = 0; i < things_; ++i) {
        Thing &t = thing_[i];
        if (!t.alive) {
            continue;
        }
        if (is_enemy(t)) {
            if (mine_.live && distance_between(t.x, t.y, mine_.x, mine_.y) <= 2) {
                mine_.live = 0;
                blast(mine_.x, mine_.y, 2);
                continue;
            }
            enemy(map, t);
        } else {
            collect(t);
        }
    }
    if (health_ <= 0) {
        health_ = 0;
        ending_ = DEAD;
    } else if (ticks_ >= limit_) {
        ending_ = TIMEUP;
    }
}

} // namespace ridge
