/* Lantern Reach: the rules. */
#include "reach.hpp"

#include <stdlib.h>

#include "cms_mesh.hpp"

namespace lantern
{

namespace
{

long sine_of(unsigned char angle)
{
    return retro_mesh_sine[angle];
}

long cosine_of(unsigned char angle)
{
    return retro_mesh_sine[static_cast<unsigned char>(angle + 64)];
}

} // namespace

int rule(int id)
{
    return static_cast<int>(rules[id].value);
}

long reach(const Sight &at)
{
    long x = at.x < 0 ? -at.x : at.x;
    long y = at.y < 0 ? -at.y : at.y;
    long z = at.z < 0 ? -at.z : at.z;
    return x > y ? (x > z ? x : z) : (y > z ? y : z);
}

unsigned short Reach::random(unsigned short range)
{
    seed_ = static_cast<unsigned short>(seed_ * 25173u + 13849u);
    return range ? static_cast<unsigned short>((seed_ >> 3) % range)
                 : static_cast<unsigned short>(0);
}

void Reach::say(unsigned char id)
{
    message_ = id;
    message_time_ = 60;
}

long Reach::price(unsigned char at_port, unsigned char good) const
{
    int percent = good == 0   ? ports[at_port].salt
                  : good == 1 ? ports[at_port].glass
                  : good == 2 ? ports[at_port].seed
                              : ports[at_port].ore;
    long value = static_cast<long>(goods[good].price) * percent / 100;
    return value < 1 ? 1 : value;
}

int Reach::cargo_used() const
{
    int i, used = 0;
    for (i = 0; i < GOODS; ++i) {
        used += cargo_[i];
    }
    return used;
}

void Reach::chart_place(unsigned char which, unsigned char &x, unsigned char &y)
{
    unsigned char row, col;
    x = 0;
    y = 0;
    for (row = 0; row < CHART_LEVEL_HEIGHT; ++row) {
        for (col = 0; col < CHART_LEVEL_WIDTH; ++col) {
            if (chart_rows[row][col] == '1' + which) {
                x = col;
                y = row;
                return;
            }
        }
    }
}

int Reach::chart_distance(unsigned char a, unsigned char b)
{
    unsigned char ax, ay, bx, by;
    chart_place(a, ax, ay);
    chart_place(b, bx, by);
    return abs(static_cast<int>(ax) - bx) + abs(static_cast<int>(ay) - by);
}

Sight Reach::seen(long x, long y, long z) const
{
    long dx = x - ship_x_, dy = y - ship_y_, dz = z - ship_z_;
    long ahead = (dx * sine_of(yaw_) + dz * cosine_of(yaw_)) / 256;
    Sight at;
    at.x = (dx * cosine_of(yaw_) - dz * sine_of(yaw_)) / 256;
    at.y = (dy * cosine_of(pitch_) - ahead * sine_of(pitch_)) / 256;
    at.z = (ahead * cosine_of(pitch_) + dy * sine_of(pitch_)) / 256;
    return at;
}

void Reach::start()
{
    int i;
    seed_ = 7411;
    credits_ = rule(RULES_start_credits);
    hull_ = rule(RULES_hull);
    for (i = 0; i < GOODS; ++i) {
        cargo_[i] = 0;
    }
    for (i = 0; i < BODIES; ++i) {
        bodies_[i].kind = BODY_NONE;
    }
    port_ = 0;
    dest_ = 1;
    cursor_ = 0;
    kills_ = 0;
    heat_ = 0;
    ending_ = PLAYING;
    yaw_ = pitch_ = 0;
    speed_ = 4;
    flash_ = hurt_ = turn_time_ = tilt_time_ = 0;
    turn_dir_ = tilt_dir_ = 0;
    message_ = message_time_ = 0;
    ship_x_ = ship_y_ = ship_z_ = 0;
    beacon_x_ = beacon_y_ = 0;
    beacon_z_ = 3000;
    mode_ = MODE_TITLE;
}

void Reach::spawn(unsigned char kind, long x, long y, long z)
{
    int i;
    for (i = 0; i < BODIES; ++i) {
        Body &b = bodies_[i];
        if (b.kind == BODY_NONE) {
            b.kind = kind;
            b.x = x;
            b.y = y;
            b.z = z;
            b.hp = static_cast<short>(kind == BODY_RAIDER   ? foes[0].hull
                                      : kind == BODY_LANCER ? foes[1].hull
                                                            : 1);
            b.cool = static_cast<unsigned char>(20 + random(30));
            b.spin = static_cast<unsigned char>(random(256));
            return;
        }
    }
}

void Reach::launch()
{
    int i, danger = ports[dest_].danger;
    long far_away = rule(RULES_leg_start) +
                    static_cast<long>(rule(RULES_leg_step)) * chart_distance(port_, dest_);
    for (i = 0; i < BODIES; ++i) {
        bodies_[i].kind = BODY_NONE;
    }
    ship_x_ = ship_y_ = ship_z_ = 0;
    yaw_ = pitch_ = 0;
    speed_ = 4;
    heat_ = 0;
    flash_ = hurt_ = turn_time_ = tilt_time_ = 0;
    beacon_x_ = static_cast<long>(random(1200)) - 600;
    beacon_y_ = static_cast<long>(random(600)) - 300;
    beacon_z_ = far_away;
    for (i = 0; i < danger; ++i) {
        /* The C game draws both numbers in one argument list, and its compiler takes the last
         * argument first: the same order here, stated. */
        long y = static_cast<long>(random(800)) - 400;
        long x = static_cast<long>(random(1600)) - 800;
        spawn(static_cast<unsigned char>(i == 1 ? BODY_LANCER : BODY_RAIDER), x, y,
              1800 + 900L * i);
    }
    spawn(BODY_ROCK, 500, -200, far_away / 2);
    spawn(BODY_ROCK, -600, 250, far_away / 4 * 3);
    mode_ = MODE_FLIGHT;
    say(TEXT_launched);
}

void Reach::damage(int amount)
{
    hull_ -= amount;
    hurt_ = 3;
    say(TEXT_hit);
    if (hull_ <= 0) {
        hull_ = 0;
        ending_ = LOST;
    }
}

void Reach::shoot()
{
    int i, best = -1;
    long best_z = rule(RULES_laser_range);
    for (i = 0; i < BODIES; ++i) {
        Sight at;
        if (bodies_[i].kind == BODY_NONE || bodies_[i].kind == BODY_POD) {
            continue;
        }
        at = seen(bodies_[i]);
        if (at.z <= 0 || at.z >= best_z || labs(at.x) * 8 > at.z + 700 ||
            labs(at.y) * 8 > at.z + 700) {
            continue;
        }
        best = i;
        best_z = at.z;
    }
    if (best < 0) {
        return;
    }
    Body &target = bodies_[best];
    target.hp = static_cast<short>(target.hp - rule(RULES_laser));
    if (target.hp > 0) {
        say(TEXT_strike);
        return;
    }
    if (target.kind == BODY_ROCK) {
        target.kind = BODY_NONE;
        say(TEXT_rock);
        return;
    }
    credits_ += foes[target.kind - BODY_RAIDER].bounty;
    ++kills_;
    target.kind = BODY_POD;
    say(TEXT_kill);
}

void Reach::move_bodies()
{
    int i;
    for (i = 0; i < BODIES; ++i) {
        Body &b = bodies_[i];
        Sight gap;
        long away;
        if (b.kind == BODY_NONE) {
            continue;
        }
        b.spin = static_cast<unsigned char>(b.spin + 2);
        gap.x = ship_x_ - b.x;
        gap.y = ship_y_ - b.y;
        gap.z = ship_z_ - b.z;
        away = reach(gap);
        if (b.kind == BODY_POD) {
            if (away < 260) {
                b.kind = BODY_NONE;
                if (cargo_used() < rule(RULES_cargo)) {
                    ++cargo_[3];
                    say(TEXT_pod);
                }
            }
        } else if (b.kind == BODY_ROCK) {
            if (away < 220) {
                b.kind = BODY_NONE;
                damage(rule(RULES_rock));
            }
        } else {
            int pace = foes[b.kind - BODY_RAIDER].speed;
            if (away > 700) {
                b.x += gap.x * pace / away;
                b.y += gap.y * pace / away;
                b.z += gap.z * pace / away;
            } else {
                b.x += pace; /* too close: slide past */
                b.z += pace;
            }
            if (b.cool) {
                --b.cool;
            } else {
                b.cool = static_cast<unsigned char>(foes[b.kind - BODY_RAIDER].delay);
                if (away < 2600 &&
                    random(100) < static_cast<unsigned short>(foes[b.kind - BODY_RAIDER].aim +
                                                              (kills_ < 20 ? kills_ : 20))) {
                    damage(foes[b.kind - BODY_RAIDER].damage);
                }
            }
        }
    }
}

void Reach::fly(unsigned int actions)
{
    long step, x, y, z;
    if (actions & CMS_ACT(left)) {
        turn_dir_ = -1;
        turn_time_ = 4;
    }
    if (actions & CMS_ACT(right)) {
        turn_dir_ = 1;
        turn_time_ = 4;
    }
    if (actions & CMS_ACT(up)) {
        tilt_dir_ = 1;
        tilt_time_ = 4;
    }
    if (actions & CMS_ACT(down)) {
        tilt_dir_ = -1;
        tilt_time_ = 4;
    }
    if ((actions & CMS_ACT(faster)) && speed_ < 8) {
        ++speed_;
    }
    if ((actions & CMS_ACT(slower)) && speed_ > 1) {
        --speed_;
    }
    if (turn_time_) {
        --turn_time_;
        yaw_ = static_cast<unsigned char>(yaw_ + turn_dir_);
    }
    if (tilt_time_) {
        signed char next =
            static_cast<signed char>(static_cast<signed char>(pitch_) + tilt_dir_);
        --tilt_time_;
        if (next >= -40 && next <= 40) {
            pitch_ = static_cast<unsigned char>(next);
        }
    }
    step = static_cast<long>(speed_) * rule(RULES_thrust);
    x = sine_of(yaw_) * cosine_of(pitch_) / 256;
    y = sine_of(pitch_);
    z = cosine_of(yaw_) * cosine_of(pitch_) / 256;
    ship_x_ += x * step / 256;
    ship_y_ += y * step / 256;
    ship_z_ += z * step / 256;
    if (heat_) {
        heat_ -= heat_ > 1 ? 2 : 1;
    }
    if (flash_) {
        --flash_;
    }
    if (hurt_) {
        --hurt_;
    }
    if ((actions & CMS_ACT(fire)) && heat_ < 80) {
        heat_ += 18;
        flash_ = 2;
        shoot();
    }
    move_bodies();
    if (ending_ >= 0) {
        return;
    }
    Sight gap;
    gap.x = beacon_x_ - ship_x_;
    gap.y = beacon_y_ - ship_y_;
    gap.z = beacon_z_ - ship_z_;
    if (reach(gap) < rule(RULES_dock_range)) {
        port_ = dest_;
        dest_ = static_cast<unsigned char>((port_ + 1) % PORTS_COUNT);
        cursor_ = 0;
        mode_ = MODE_DOCK;
        say(TEXT_docked);
    }
}

void Reach::trade(unsigned int actions)
{
    long cost = price(port_, cursor_);
    if (actions & CMS_ACT(up)) {
        cursor_ = static_cast<unsigned char>((cursor_ + GOODS - 1) % GOODS);
    }
    if (actions & CMS_ACT(down)) {
        cursor_ = static_cast<unsigned char>((cursor_ + 1) % GOODS);
    }
    if (actions & CMS_ACT(right)) {
        if (credits_ >= cost && cargo_used() < rule(RULES_cargo)) {
            ++cargo_[cursor_];
            credits_ -= cost;
        } else {
            say(TEXT_nofunds);
        }
    }
    if ((actions & CMS_ACT(left)) && cargo_[cursor_]) {
        --cargo_[cursor_];
        credits_ += cost;
    }
    if (actions & CMS_ACT(faster)) {
        if (credits_ >= rule(RULES_repair_price) && hull_ < rule(RULES_hull)) {
            credits_ -= rule(RULES_repair_price);
            hull_ += 10;
            if (hull_ > rule(RULES_hull)) {
                hull_ = rule(RULES_hull);
            }
            say(TEXT_repaired);
        }
    }
    if (actions & CMS_ACT(fire)) {
        mode_ = MODE_CHART;
    }
}

void Reach::step(unsigned int actions)
{
    if (ending_ >= 0) {
        return;
    }
    if (actions & CMS_ACT(quit)) {
        ending_ = QUIT;
        return;
    }
    if (message_time_) {
        --message_time_;
    }
    if (mode_ == MODE_TITLE) {
        if (actions & CMS_ACT(fire)) {
            mode_ = MODE_DOCK;
            say(TEXT_docked);
        }
    } else if (mode_ == MODE_DOCK) {
        trade(actions);
    } else if (mode_ == MODE_CHART) {
        if (actions & CMS_ACT(left)) {
            do {
                dest_ = static_cast<unsigned char>((dest_ + PORTS_COUNT - 1) % PORTS_COUNT);
            } while (dest_ == port_);
        }
        if (actions & CMS_ACT(right)) {
            do {
                dest_ = static_cast<unsigned char>((dest_ + 1) % PORTS_COUNT);
            } while (dest_ == port_);
        }
        if (actions & CMS_ACT(down)) {
            mode_ = MODE_DOCK;
        } else if (actions & CMS_ACT(fire)) {
            launch();
        }
    } else {
        fly(actions);
    }
    if (mode_ == MODE_DOCK && ending_ < 0 && credits_ >= rule(RULES_goal_credits)) {
        ending_ = WON;
    }
}

} // namespace lantern
