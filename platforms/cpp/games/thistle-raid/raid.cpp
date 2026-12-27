/* Thistle Raid: the rules. */
#include "raid.hpp"

#include <stdlib.h>
#include <string.h>

namespace thistle
{

int rule(int id)
{
    return static_cast<int>(rules[id].value);
}

long wrap(long along)
{
    along %= LENGTH;
    return along < 0 ? along + LENGTH : along;
}

unsigned short Raid::random(unsigned short range)
{
    seed_ = static_cast<unsigned short>(seed_ * 25173u + 13849u);
    return range ? static_cast<unsigned short>((seed_ >> 3) % range)
                 : static_cast<unsigned short>(0);
}

void Raid::say(unsigned char id)
{
    message_ = id;
    message_time_ = 50;
}

int Raid::quota() const
{
    return rule(mission_ == 0   ? RULES_quota_one
                : mission_ == 1 ? RULES_quota_two
                : mission_ == 2 ? RULES_quota_three
                                : RULES_quota_four);
}

char Raid::cell(int row, int column) const
{
    if (column < 0 || column >= MAP_WIDTH) {
        return '.';
    }
    row %= MAP_HEIGHT;
    if (row < 0) {
        row += MAP_HEIGHT;
    }
    return map_[MAP_HEIGHT - 1 - row][column];
}

void Raid::set_cell(int row, int column, char value)
{
    row %= MAP_HEIGHT;
    if (row < 0) {
        row += MAP_HEIGHT;
    }
    if (column >= 0 && column < MAP_WIDTH) {
        map_[MAP_HEIGHT - 1 - row][column] = value;
    }
}

int Raid::kind_of(char c)
{
    int i;
    for (i = 0; i < KINDS_COUNT; ++i) {
        if (kinds[i].symbol[0] == c) {
            return i;
        }
    }
    return -1;
}

/* The first runway cell from the start of the valley. */
void Raid::find_strip(int &row, int &column) const
{
    int a, c;
    for (a = 0; a < MAP_HEIGHT; ++a) {
        for (c = 0; c < MAP_WIDTH; ++c) {
            if (cell(a, c) == 'R') {
                row = a;
                column = c;
                return;
            }
        }
    }
    row = 0;
    column = MAP_WIDTH / 2;
}

void Raid::park()
{
    int row, column, k;
    find_strip(row, column);
    along_ = static_cast<long>(row) * 16 + 8;
    across_ = static_cast<short>(column * 16 + 16);
    altitude_ = 0;
    flight_ = ON_GROUND;
    speed_ = 0;
    bank_ = 0;
    armor_ = static_cast<unsigned char>(rule(RULES_armor));
    fuel_ = static_cast<short>(rule(RULES_fuel));
    bomb_count_ = static_cast<short>(rule(RULES_bombs));
    ammo_ = static_cast<short>(rule(RULES_ammo));
    for (k = 0; k < BOMBS; ++k) {
        bombs_[k].live = 0;
    }
    for (k = 0; k < SHOTS; ++k) {
        shots_[k].live = 0;
    }
    for (k = 0; k < SHELLS; ++k) {
        shells_[k].live = 0;
    }
}

void Raid::load_mission()
{
    const char *const *rows = mission_ == 0   ? mission1_rows
                              : mission_ == 1 ? mission2_rows
                              : mission_ == 2 ? mission3_rows
                                              : mission4_rows;
    int row;
    for (row = 0; row < MAP_HEIGHT; ++row) {
        memcpy(map_[row], rows[row], MAP_WIDTH);
    }
    done_ = 0;
    park();
    mode_ = MODE_BRIEF;
}

void Raid::start()
{
    int k;
    seed_ = 7411;
    mission_ = 0;
    score_ = 0;
    ending_ = PLAYING;
    ticks_ = 0;
    message_ = 0;
    message_time_ = 0;
    hit_flash_ = 0;
    lives_ = static_cast<unsigned char>(rule(RULES_lives));
    for (k = 0; k < BLASTS; ++k) {
        blasts_[k].live = 0;
    }
    load_mission();
    mode_ = MODE_TITLE;
}

void Raid::explode(long along, short across)
{
    int k;
    for (k = 0; k < BLASTS; ++k) {
        if (!blasts_[k].live) {
            blasts_[k].live = 1;
            blasts_[k].along = along;
            blasts_[k].across = across;
            blasts_[k].life = 8;
            return;
        }
    }
}

void Raid::crash()
{
    explode(along_, across_);
    hit_flash_ = 8;
    if (lives_) {
        --lives_;
    }
    if (!lives_) {
        ending_ = LOST;
        return;
    }
    park();
    say(TEXT_crash);
}

/* Destroys the target in a cell. Strafing only harms soft targets. */
bool Raid::hit_cell(int row, int column, bool strafe)
{
    char c = cell(row, column);
    int kind = kind_of(c);
    if (kind < 0 || !kinds[kind].score) {
        return false;
    }
    if (strafe && !kinds[kind].soft) {
        return false;
    }
    set_cell(row, column, c == 'B' ? '~' : 'x');
    score_ += kinds[kind].score;
    explode(wrap(static_cast<long>(row) * 16 + 8), static_cast<short>(column * 16 + 8));
    ++done_;
    say(done_ == quota() ? TEXT_quota : TEXT_target);
    return true;
}

void Raid::drop_bomb()
{
    int k;
    if (!bomb_count_ || flight_ != IN_AIR) {
        return;
    }
    for (k = 0; k < BOMBS; ++k) {
        if (!bombs_[k].live) {
            bombs_[k].live = 1;
            bombs_[k].along = along_;
            bombs_[k].across = across_;
            bombs_[k].height = altitude_;
            bombs_[k].speed = speed_;
            --bomb_count_;
            return;
        }
    }
}

void Raid::fire_guns()
{
    int k;
    if (!ammo_ || flight_ != IN_AIR) {
        return;
    }
    for (k = 0; k < SHOTS; ++k) {
        if (!shots_[k].live) {
            shots_[k].live = 1;
            shots_[k].along = along_ + 12;
            shots_[k].across = across_;
            shots_[k].height = altitude_;
            shots_[k].life = 9;
            --ammo_;
            return;
        }
    }
}

void Raid::move_weapons()
{
    int k;
    for (k = 0; k < BOMBS; ++k) {
        Drop &b = bombs_[k];
        if (!b.live) {
            continue;
        }
        b.along = wrap(b.along + b.speed);
        b.height = static_cast<short>(b.height - rule(RULES_bomb_fall));
        if (b.height <= 0) {
            int i = static_cast<int>(b.along / 16), j = b.across / 16;
            b.live = 0;
            if (!hit_cell(i, j, false) && !hit_cell(i + 1, j, false) &&
                !hit_cell(i - 1, j, false) && !hit_cell(i, j + 1, false) &&
                !hit_cell(i, j - 1, false)) {
                explode(b.along, b.across);
            }
        }
    }
    for (k = 0; k < SHOTS; ++k) {
        Drop &s = shots_[k];
        if (!s.live) {
            continue;
        }
        s.along = wrap(s.along + 14);
        /* Low down the guns point at the ground; higher up the rounds only sink slowly. */
        s.height = static_cast<short>(s.height -
                                      (altitude_ <= rule(RULES_strafe_height) ? 4 : 1));
        if (!--s.life) {
            s.live = 0;
        }
        if (s.height <= 0 || s.life == 0) {
            int i = static_cast<int>(s.along / 16), j = s.across / 16;
            s.live = 0;
            if (s.height <= 4) {
                hit_cell(i, j, true);
            }
        }
    }
    for (k = 0; k < BLASTS; ++k) {
        if (blasts_[k].live && !--blasts_[k].life) {
            blasts_[k].live = 0;
        }
    }
}

/* Gun pits ahead of the plane fire where it will be; the burst shows before it can hurt. */
void Raid::flak()
{
    int i, j, k, here = static_cast<int>(along_ / 16);
    for (i = here + 3; i < here + 14; ++i) {
        for (j = 0; j < MAP_WIDTH; ++j) {
            if (cell(i, j) != 'G') {
                continue;
            }
            if ((ticks_ + static_cast<unsigned>(i * 7 + j * 3)) %
                static_cast<unsigned>(rule(RULES_flak_delay))) {
                continue;
            }
            if (abs(j - across_ / 16) > 6) {
                continue;
            }
            for (k = 0; k < SHELLS; ++k) {
                if (!shells_[k].live) {
                    Drop &s = shells_[k];
                    s.live = 1;
                    s.life = 9;
                    s.along = wrap(along_ + static_cast<long>(speed_) * 8 +
                                   static_cast<long>(random(25)) - 12);
                    s.across =
                        static_cast<short>(across_ + static_cast<short>(random(33)) - 16);
                    s.height =
                        static_cast<short>(altitude_ + static_cast<short>(random(13)) - 6);
                    break;
                }
            }
        }
    }
    for (k = 0; k < SHELLS; ++k) {
        Drop &s = shells_[k];
        if (!s.live) {
            continue;
        }
        if (--s.life == 3) {
            long ahead = wrap(s.along - along_ + LENGTH / 2) - LENGTH / 2;
            if (flight_ == IN_AIR && labs(ahead) < 14 && abs(s.across - across_) < 14 &&
                abs(s.height - altitude_) < 10) {
                hit_flash_ = 4;
                say(TEXT_flak);
                if (!armor_ || !--armor_) {
                    crash();
                    return;
                }
            }
        }
        if (!s.life) {
            s.live = 0;
        }
    }
}

void Raid::fly(unsigned int actions)
{
    int i, j;
    ++ticks_;
    if (hit_flash_) {
        --hit_flash_;
    }
    bank_ = 0;
    if ((actions & CMS_ACT(faster)) && speed_ < rule(RULES_top_speed)) {
        ++speed_;
    }
    if ((actions & CMS_ACT(slower)) && speed_ > (flight_ == IN_AIR ? 2 : 0)) {
        --speed_;
    }
    if (actions & CMS_ACT(left)) {
        across_ = static_cast<short>(across_ - 4);
        bank_ = 1;
    }
    if (actions & CMS_ACT(right)) {
        across_ = static_cast<short>(across_ + 4);
        bank_ = 2;
    }
    if (across_ < 8) {
        across_ = 8;
    }
    if (across_ > MAP_WIDTH * 16 - 8) {
        across_ = static_cast<short>(MAP_WIDTH * 16 - 8);
    }
    along_ = wrap(along_ + speed_);
    i = static_cast<int>(along_ / 16);
    j = across_ / 16;

    if (flight_ == ON_GROUND) {
        if (cell(i, j) != 'R') {
            if (speed_) {
                say(TEXT_ran_off);
                crash();
                return;
            }
        }
        if ((actions & CMS_ACT(up)) && speed_ >= rule(RULES_lift_speed) && fuel_ > 0) {
            flight_ = IN_AIR;
            altitude_ = 4;
            say(TEXT_airborne);
        } else if (!speed_) {
            if (done_ >= quota()) {
                if (mission_ == MISSIONS - 1) {
                    ending_ = WON;
                    return;
                }
                ++mission_;
                ++lives_; /* a fresh crate for every valley cleared */
                score_ += fuel_;
                load_mission();
                return;
            }
            if (fuel_ < rule(RULES_fuel) || bomb_count_ < rule(RULES_bombs) ||
                ammo_ < rule(RULES_ammo) || armor_ < rule(RULES_armor)) {
                fuel_ = static_cast<short>(rule(RULES_fuel));
                bomb_count_ = static_cast<short>(rule(RULES_bombs));
                ammo_ = static_cast<short>(rule(RULES_ammo));
                armor_ = static_cast<unsigned char>(rule(RULES_armor));
                say(TEXT_rearmed);
            }
        }
    } else {
        int kind;
        if ((actions & CMS_ACT(up)) && fuel_ > 0) {
            altitude_ = static_cast<short>(altitude_ + 4);
        }
        if (actions & CMS_ACT(down)) {
            altitude_ = static_cast<short>(altitude_ - 4);
        }
        if (altitude_ > rule(RULES_ceiling)) {
            altitude_ = static_cast<short>(rule(RULES_ceiling));
        }
        if (!(ticks_ & 7)) {
            if (fuel_ > 0) {
                if (!--fuel_) {
                    say(TEXT_dry);
                }
            } else {
                altitude_ = static_cast<short>(altitude_ - 4);
            }
        }
        if (altitude_ <= 0) {
            altitude_ = 0;
            if (cell(i, j) == 'R' && speed_ <= rule(RULES_landing_speed)) {
                flight_ = ON_GROUND;
                say(TEXT_landed);
            } else {
                crash();
                return;
            }
        }
        kind = kind_of(cell(i, j));
        if (kind >= 0 && altitude_ < kinds[kind].height) {
            crash();
            return;
        }
    }
    if (actions & CMS_ACT(fire)) {
        fire_guns();
    }
    if (actions & CMS_ACT(bomb)) {
        drop_bomb();
    }
    move_weapons();
    if (flight_ == IN_AIR) {
        flak();
    }
}

void Raid::step(unsigned int actions)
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
        if (actions & (CMS_ACT(fire) | CMS_ACT(bomb))) {
            mode_ = MODE_BRIEF;
        }
    } else if (mode_ == MODE_BRIEF) {
        if (actions & (CMS_ACT(fire) | CMS_ACT(bomb))) {
            mode_ = MODE_PLAY;
            say(TEXT_takeoff);
        }
    } else {
        fly(actions);
    }
}

} // namespace thistle
