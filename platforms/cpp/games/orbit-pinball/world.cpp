/* The rules of Orbit Pinball: the tile map, the state of a game and its scoring. The physics are in
 * physics.cpp. */
#include "world.hpp"

#include "table_data.hpp"

namespace
{

const int BONUS_STEPS = 9;
const int MULTIPLIER_MAX = 5;
const int PLUNGE_X = 178;
const int PLUNGE_Y = 545;
const int BONUS_FRAMES = 90;

} // namespace

namespace pinball
{

int World::flipper_x(int side)
{
    return flippers[side].x;
}

int World::flipper_y(int side)
{
    return flippers[side].y;
}

unsigned World::plunge_max()
{
    return tuning[0].plunge_max;
}

unsigned World::balls()
{
    return tuning[0].balls;
}

unsigned long World::target_score()
{
    return tuning[0].target_score;
}

unsigned long World::bonus_award() const
{
    return (unsigned long)bonus[bonus_index_].value * multiplier_;
}

void World::set(int column, int row, int tile)
{
    if (column < 0 || row < 0 || column >= COLUMNS || row >= ROWS) {
        return;
    }
    if (map_[row * COLUMNS + column] != tile) {
        map_[row * COLUMNS + column] = (unsigned char)tile;
        dirty_ = true;
    }
}

/* Slingshots are drawn along their segments. */
void World::set_sling(int side, bool lit)
{
    int k;
    for (k = 0; k < SEGS_COUNT; ++k) {
        int n, step, ax, ay, dx, dy, length;
        if (segs[k].kind != (side ? SEGMENT_SLING_RIGHT : SEGMENT_SLING_LEFT)) {
            continue;
        }
        ax = segs[k].x1;
        ay = segs[k].y1;
        dx = segs[k].x2 - ax;
        dy = segs[k].y2 - ay;
        length = dx < 0 ? -dx : dx;
        if ((dy < 0 ? -dy : dy) > length) {
            length = dy < 0 ? -dy : dy;
        }
        n = length / 3 + 1;
        for (step = 0; step <= n; ++step) {
            set((ax + dx * step / n) >> 3, (ay + dy * step / n) >> 3,
                lit ? SLING_LIT : SLING_PLAIN);
        }
    }
}

void World::show_targets()
{
    int k;
    for (k = 0; k < SEGS_COUNT; ++k) {
        if (segs[k].kind == SEGMENT_TARGET) {
            set(segs[k].x1 >> 3, segs[k].y1 >> 3,
                target_up_[segs[k].arg] ? TARGET_UP : TARGET_DOWN);
        }
    }
}

void World::show_lanes()
{
    int k;
    for (k = 0; k < LANES_COUNT; ++k) {
        int tile;
        if (lanes[k].kind == LANE_TOP) {
            tile = lane_lit_[lanes[k].arg] ? LANE_ON : LANE_OFF;
        } else if (lanes[k].kind == LANE_ORBIT) {
            tile = orbit_wait_ > 0 ? ORBIT_ON : ORBIT_OFF;
        } else {
            tile = bonus_wait_ > 0 ? BONUS_ON : BONUS_OFF;
        }
        set((lanes[k].x + lanes[k].w / 2) >> 3, (lanes[k].y + lanes[k].h / 2) >> 3, tile);
    }
}

void World::show_bumper(int index)
{
    int column = (bumpers[index].x - 8) >> 3, row = (bumpers[index].y - 8) >> 3;
    int base = BUMPER + (bumper_lit_[index] ? 4 : 0);
    set(column, row, base);
    set(column + 1, row, base + 1);
    set(column, row + 1, base + 2);
    set(column + 1, row + 1, base + 3);
}

/* The tile map from the rows table, with the table's objects on it. */
void World::build_map()
{
    int row, column, i;
    for (row = 0; row < ROWS; ++row) {
        for (column = 0; column < COLUMNS; ++column) {
            char c = rows[row].cells[column];
            map_[row * COLUMNS + column] = (unsigned char)(c == '#'   ? SOLID
                                                           : c == 'W' ? WALL
                                                           : c == '|' ? RAIL
                                                           : c == '.' ? STAR
                                                                      : FELT);
        }
    }
    for (i = 0; i < BUMPERS; ++i) {
        show_bumper(i);
    }
    set_sling(0, false);
    set_sling(1, false);
    show_targets();
    show_lanes();
    dirty_ = true;
}

void World::new_ball()
{
    int i;
    state_ = WAIT;
    x_ = (long)PLUNGE_X * 256;
    y_ = (long)PLUNGE_Y * 256;
    vx_ = 0;
    vy_ = 0;
    charge_ = 0;
    plunge_hold_ = 0;
    left_hold_ = 0;
    right_hold_ = 0;
    flipper_[0] = 0;
    flipper_[1] = 0;
    tilt_ = false;
    nudges_ = 0;
    skill_lock_ = 255;
    stuck_ = 0;
    message_ = NO_MESSAGE;
    if (ball_ == 0) {
        ball_ = 1;
    }
    for (i = 0; i < TARGETS; ++i) {
        target_up_[i] = 1;
    }
    for (i = 0; i < TOP_LANES; ++i) {
        lane_lit_[i] = 0;
    }
    show_targets();
    show_lanes();
}

void World::reset()
{
    int i;
    frame_ = 0;
    score_ = 0;
    ball_ = 1;
    multiplier_ = 1;
    bonus_index_ = 0;
    bumper_hits_ = 0;
    outcome_ = 0;
    save_ = 0;
    skill_ = 0;
    skill_left_ = 0;
    orbit_wait_ = 0;
    bonus_wait_ = 0;
    rolled_over_ = false;
    timer_ = 0;
    last_bonus_ = 0;
    event_ = NOTHING;
    nudge_decay_ = 0;
    stuck_direction_ = 0;
    for (i = 0; i < BUMPERS; ++i) {
        bumper_lit_[i] = 0;
    }
    sling_lit_[0] = 0;
    sling_lit_[1] = 0;
    build_map();
    new_ball();
    camera_row_ = ROWS - VIEW_ROWS;
    dirty_ = true;
}

void World::flip_left()
{
    left_hold_ = tuning[0].flip_hold;
}

void World::flip_right()
{
    right_hold_ = tuning[0].flip_hold;
}

void World::plunge()
{
    plunge_hold_ = tuning[0].plunge_hold;
}

void World::nudge()
{
    if (state_ != PLAY || tilt_) {
        return;
    }
    ++nudges_;
    nudge_decay_ = 150;
    stuck_direction_ ^= 1;
    vx_ += stuck_direction_ ? 160 : -160;
    vy_ -= 220;
    if (nudges_ >= tuning[0].tilt_limit) {
        tilt_ = true;
        message_ = TILT;
        message_timer_ = 200;
        event_ = TILTED;
    }
}

void World::add_bonus(int steps)
{
    if (bonus_index_ + steps > BONUS_STEPS) {
        bonus_index_ = BONUS_STEPS;
    } else {
        bonus_index_ = (unsigned char)(bonus_index_ + steps);
    }
}

void World::say(Message message)
{
    message_ = (unsigned char)message;
    message_timer_ = 120;
}

void World::target_hit(int segment)
{
    int i;
    bool all = true;
    if (!target_up_[segs[segment].arg]) {
        return;
    }
    target_up_[segs[segment].arg] = 0;
    show_targets();
    score_ += (unsigned long)scores[0].target * multiplier_;
    add_bonus(1);
    event_ = TARGET;
    for (i = 0; i < TARGETS; ++i) {
        if (target_up_[i]) {
            all = false;
        }
    }
    if (all) {
        score_ += (unsigned long)scores[0].bank * multiplier_;
        add_bonus(2);
        if (multiplier_ < MULTIPLIER_MAX) {
            ++multiplier_;
        }
        say(BANK);
        for (i = 0; i < TARGETS; ++i) {
            target_up_[i] = 1;
        }
        show_targets();
    }
}

void World::lane_hit(int lane)
{
    int i;
    bool all = true;
    switch (lanes[lane].kind) {
        case LANE_TOP:
            if (lane_lit_[lanes[lane].arg]) {
                return;
            }
            lane_lit_[lanes[lane].arg] = 1;
            score_ += (unsigned long)scores[0].lane * multiplier_;
            add_bonus(1);
            event_ = LANE;
            if (skill_left_ && lanes[lane].arg == skill_lock_) {
                score_ += (unsigned long)scores[0].skill;
                say(SKILL);
            }
            skill_left_ = 0;
            for (i = 0; i < TOP_LANES; ++i) {
                if (!lane_lit_[i]) {
                    all = false;
                }
            }
            if (all) {
                if (multiplier_ < MULTIPLIER_MAX) {
                    ++multiplier_;
                }
                say(MULTIPLIER);
                for (i = 0; i < TOP_LANES; ++i) {
                    lane_lit_[i] = 0;
                }
            }
            break;
        case LANE_ORBIT:
            if (orbit_wait_) {
                return;
            }
            orbit_wait_ = 90;
            score_ += (unsigned long)scores[0].orbit * multiplier_;
            add_bonus(2);
            say(ORBIT);
            event_ = LANE;
            break;
        default:
            if (bonus_wait_) {
                return;
            }
            bonus_wait_ = 90;
            score_ += (unsigned long)scores[0].bonus_lane * multiplier_;
            add_bonus(1);
            event_ = LANE;
            break;
    }
    show_lanes();
}

void World::sense()
{
    int k;
    int px = (int)(x_ / 256), py = (int)(y_ / 256);
    for (k = 0; k < LANES_COUNT; ++k) {
        if (px >= lanes[k].x && px < lanes[k].x + lanes[k].w && py >= lanes[k].y &&
            py < lanes[k].y + lanes[k].h) {
            lane_hit(k);
        }
    }
}

void World::launch()
{
    long speed = (long)tuning[0].plunge_min + (long)charge_ * tuning[0].plunge_step;
    if (speed > MAX_SPEED) {
        speed = MAX_SPEED;
    }
    vx_ = 0;
    vy_ = -speed;
    state_ = PLAY;
    skill_lock_ = skill_;
    skill_left_ = tuning[0].skill_frames;
    charge_ = 0;
    if (save_ == 0 && !rolled_over_) {
        save_ = tuning[0].save_frames;
    }
    event_ = LAUNCH;
}

void World::drain()
{
    unsigned long award;
    event_ = DRAIN;
    if (save_ > 0 && !tilt_) {
        save_ = 0;
        rolled_over_ = true;
        new_ball();
        say(SAVED);
        return;
    }
    rolled_over_ = false;
    award = tilt_ ? 0UL : bonus_award();
    last_bonus_ = award;
    score_ += award;
    save_ = 0;
    state_ = BONUS;
    timer_ = BONUS_FRAMES;
}

void World::next_ball()
{
    if (ball_ >= tuning[0].balls) {
        state_ = OVER;
        outcome_ = (signed char)(score_ >= tuning[0].target_score ? 1 : -1);
        return;
    }
    ++ball_;
    multiplier_ = 1;
    bonus_index_ = 0;
    new_ball();
}

/* The camera moves in whole rows so that the ball stays inside the middle of the view. */
void World::follow()
{
    int top = camera_row_ * 8, by = (int)(y_ / 256), row = camera_row_;
    if (by - top < 48) {
        row = (by - 100) / 8;
    } else if (by - top > 184 - 48) {
        row = (by - 84) / 8;
    }
    if (row < 0) {
        row = 0;
    }
    if (row > ROWS - VIEW_ROWS) {
        row = ROWS - VIEW_ROWS;
    }
    if (row != camera_row_) {
        camera_row_ = (unsigned char)row;
        dirty_ = true;
    }
}

void World::timers()
{
    if (left_hold_) {
        --left_hold_;
    }
    if (right_hold_) {
        --right_hold_;
    }
    if (message_timer_ && --message_timer_ == 0) {
        message_ = NO_MESSAGE;
    }
    if (nudge_decay_ && --nudge_decay_ == 0 && nudges_) {
        --nudges_;
        if (nudges_) {
            nudge_decay_ = 150;
        }
    }
    if (orbit_wait_ && --orbit_wait_ == 0) {
        show_lanes();
    }
    if (bonus_wait_ && --bonus_wait_ == 0) {
        show_lanes();
    }
    if (skill_left_) {
        --skill_left_;
    }
}

void World::wait_for_plunger()
{
    move_flippers(1);
    skill_ = (unsigned char)((frame_ >> 4) % TOP_LANES);
    if (plunge_hold_) {
        --plunge_hold_;
        if (charge_ < tuning[0].plunge_max) {
            ++charge_;
        }
    } else if (charge_) {
        launch();
    }
}

/* A ball that rests where no flipper can reach gets a small kick, like a ball search; one that fell
 * back into the plunger lane waits there for the next launch. */
void World::unstick()
{
    long ax = vx_ < 0 ? -vx_ : vx_;
    long ay = vy_ < 0 ? -vy_ : vy_;
    if (ax + ay < 24 && y_ < (long)PLUNGE_Y * 256 - 4 * 256) {
        if (++stuck_ > 120) {
            stuck_ = 0;
            stuck_direction_ ^= 1;
            vx_ += stuck_direction_ ? 600 : -600;
            vy_ -= 900;
        }
    } else {
        stuck_ = 0;
    }
    if (x_ > 173L * 256 && y_ > (long)(PLUNGE_Y - 2) * 256 && ay < 64) {
        x_ = (long)PLUNGE_X * 256;
        y_ = (long)PLUNGE_Y * 256;
        vx_ = 0;
        vy_ = 0;
        state_ = WAIT;
        charge_ = 0;
        plunge_hold_ = 0;
    }
}

void World::tick()
{
    ++frame_;
    timers();
    if (state_ == OVER) {
        move_flippers(1);
        return;
    }
    if (state_ == BONUS) {
        move_flippers(1);
        if (timer_ && --timer_ == 0) {
            next_ball();
        }
        return;
    }
    if (state_ == WAIT) {
        wait_for_plunger();
        return;
    }
    if (save_) {
        --save_;
    }
    step_ball();
    if (y_ > (long)DRAIN_Y * 256) {
        drain();
        return;
    }
    unstick();
    follow();
}

} // namespace pinball
