/* The rules of Sunset Circuit. */
#include "track_data.hpp"

namespace
{

const int FRAMES_PER_SECOND = 30;
const int FAR_SIDE = 2048;
const int COUNTDOWN = 105;

short magnitude(short v)
{
    return v < 0 ? (short)-v : v;
}

short lane_position(int lane)
{
    return (short)((lane * 41) / 4);
}

} // namespace

namespace race
{

short percent(short x)
{
    return (short)(((long)x * 25) >> 8);
}

int World::objects()
{
    return TRK_OBJECTS;
}

short World::object_offset(int index)
{
    return trk_obj_offset[index];
}

Kind World::object_kind(int index) const
{
    return (Kind)kind_[trk_obj_type[index]];
}

int World::laps()
{
    return TRK_LAPS;
}

unsigned short World::distance_to(unsigned short position) const
{
    unsigned short from = player_.pos;
    return (unsigned short)(position >= from ? position - from
                                             : (unsigned short)(LAP_LENGTH - from) + position);
}

void World::place(Car &car, unsigned short position)
{
    int s = 0;
    unsigned short length;
    while (s + 1 < TRK_SEGMENTS && position >= (length = segment_length(s))) {
        position = (unsigned short)(position - length);
        ++s;
    }
    car.segment = (unsigned char)s;
    car.off = position;
    car.pos = (unsigned short)(segment_start(s) + position);
}

/* Moves a car forward; returns the index of the segment it just left, or -1. */
int World::advance(Car &car)
{
    unsigned short t = (unsigned short)(car.frac + car.speed * 5u);
    unsigned short units = (unsigned short)(t >> 11), length;
    int left = -1;
    car.frac = (unsigned short)(t & 2047u);
    car.pos = (unsigned short)(car.pos + units);
    car.off = (unsigned short)(car.off + units);
    length = segment_length(car.segment);
    if (car.off >= length) {
        car.off = (unsigned short)(car.off - length);
        left = car.segment;
        if (++car.segment >= TRK_SEGMENTS) {
            car.segment = 0;
            car.pos = car.off;
        }
    }
    return left;
}

void World::say(const char *text)
{
    message_ = text;
    message_time_ = 60;
}

/* Band depths, object positions and what each object type looks like. */
void World::init()
{
    int j, s, t, n, first;
    int o = 0;
    for (j = 0; j < BANDS; ++j) {
        int middle = LINES - j * BAND - BAND / 2;
        depth_[j] = (unsigned short)(ZK / middle);
        step_[j] = (unsigned short)(depth_[j] - (j ? depth_[j - 1] : 0));
        road_[j].half_width = (short)((128L * TRK_ROAD_WIDTH / 100) * middle / LINES);
    }
    for (s = 0; s < TRK_SEGMENTS; ++s) {
        unsigned short length;
        n = 0;
        first = (unsigned char)o;
        while (o < TRK_OBJECTS && trk_obj_segment[o] == s) {
            ++o;
            ++n;
        }
        length = segment_length(s);
        for (t = 0; t < n; ++t) {
            object_position_[first + t] =
                (unsigned short)(segment_start(s) + (unsigned short)((unsigned long)length *
                                                                     (2u * t + 1u) / (2u * n)));
        }
    }
    for (t = 0; t < TRK_TYPES; ++t) {
        kind_[t] = PALM;
        if (strstr(trk_obj_types[t], "sign")) {
            kind_[t] = SIGN;
        }
        if (strstr(trk_obj_types[t], "board")) {
            kind_[t] = BOARD;
        }
    }
    lap_segment_ =
        TRK_CHECKPOINTS ? trk_checkpoints[TRK_CHECKPOINTS - 1] : (unsigned char)(TRK_SEGMENTS - 1);
}

void World::reset()
{
    int i;
    memset(&player_, 0, sizeof player_);
    rival_count_ = TRK_CARS < MAX_RIVALS ? TRK_CARS : MAX_RIVALS;
    for (i = 0; i < rival_count_; ++i) {
        memset(&rivals_[i], 0, sizeof rivals_[i]);
        place(rivals_[i], (unsigned short)(48u * (i + 1u)));
        rivals_[i].x = lane_position(trk_car_lane[i]);
        rivals_[i].lane = rivals_[i].x;
    }
    state_ = COUNTING;
    count_ = COUNTDOWN;
    frame_ = 0;
    crash_ = 0;
    crashes_ = 0;
    bump_ = 0;
    time_ = (short)tuning[0].start_time;
    seconds_ = 0;
    checkpoint_ = 0;
    throttle_ = 0;
    brake_ = 0;
    steer_ = 0;
    score_ = 0;
    outcome_ = 0;
    next_object_ = 0;
    ignored_object_ = 0xFFFF;
    message_ = "";
    message_time_ = 0;
}

int World::rank() const
{
    int i, rank = 1;
    for (i = 0; i < rival_count_; ++i) {
        if (rivals_[i].lap > player_.lap ||
            (rivals_[i].lap == player_.lap && rivals_[i].pos > player_.pos)) {
            ++rank;
        }
    }
    return rank;
}

void World::finish()
{
    int i, rank = 1;
    for (i = 0; i < rival_count_; ++i) {
        if (rivals_[i].done) {
            ++rank;
        }
    }
    score_ += (unsigned long)(6 - (rank > 5 ? 5 : rank)) * 1000u;
    outcome_ = (signed char)(rank <= tuning[0].podium ? 1 : -2);
    state_ = OVER;
}

/* The player has left a segment: checkpoint and lap logic. */
void World::passed(int segment)
{
#if TRK_CHECKPOINTS
    if (trk_checkpoints[checkpoint_] != segment) {
        return;
    }
    time_ = (short)(time_ + tuning[0].bonus_time);
    score_ += 500;
    if (segment != lap_segment_) {
        ++checkpoint_;
        say("CHECKPOINT");
        return;
    }
    checkpoint_ = 0;
    if (++player_.lap >= TRK_LAPS) {
        player_.lap = TRK_LAPS;
        finish();
        return;
    }
    say("LAP DONE");
#else
    if (segment != lap_segment_) {
        return;
    }
    if (++player_.lap >= TRK_LAPS) {
        player_.lap = TRK_LAPS;
        finish();
        return;
    }
    time_ = (short)(time_ + tuning[0].bonus_time);
    say("LAP DONE");
#endif
}

void World::crashed()
{
    player_.speed = 0;
    crash_ = 36;
    ++crashes_;
    say("CRASH!");
    if (crashes_ > tuning[0].crashes) {
        outcome_ = -3;
        state_ = OVER;
    }
}

/* Roadside objects within the next slice and a half. */
void World::hit_objects(bool &hit)
{
    unsigned short o;
    hit = false;
    while (next_object_ < TRK_OBJECTS && object_position_[next_object_] < player_.pos) {
        ++next_object_;
    }
    for (o = next_object_; o < TRK_OBJECTS; ++o) {
        unsigned short d = (unsigned short)(object_position_[o] - player_.pos);
        if (d > 24) {
            break;
        }
        if (o != ignored_object_) {
            Kind kind = object_kind(o);
            short half = (short)(kind == BOARD ? 24 : kind == SIGN ? 10 : 14);
            if (magnitude((short)(percent(player_.x) - trk_obj_offset[o])) < half &&
                player_.speed > 0) {
                ignored_object_ = o;
                crashed();
                hit = true;
                return;
            }
        }
    }
}

void World::drive()
{
    unsigned short top = (unsigned short)(tuning[0].top_speed * 16u), cap;
    bool off_road = player_.x > 1024 || player_.x < -1024;
    bool hit;
    short curve;
    int left;
    cap = off_road ? (unsigned short)(top / 4) : top;
    if (crash_) {
        if (--crash_ == 0) {
            if (player_.x > 614) {
                player_.x = 614;
            }
            if (player_.x < -614) {
                player_.x = -614;
            }
            ignored_object_ = 0xFFFF;
        }
        player_.speed = 0;
        return;
    }
    if (brake_) {
        --brake_;
        player_.speed =
            player_.speed > 160 ? (unsigned short)(player_.speed - 160) : (unsigned short)0;
    } else if (throttle_ && player_.speed < cap) {
        player_.speed = (unsigned short)(player_.speed + tuning[0].accel * 2u);
        if (player_.speed > cap) {
            player_.speed = cap;
        }
    } else if (player_.speed > cap) {
        player_.speed = (unsigned short)(player_.speed - (off_road ? 70 : 24));
        if (player_.speed < cap) {
            player_.speed = cap;
        }
    } else {
        player_.speed =
            player_.speed > 14 ? (unsigned short)(player_.speed - 14) : (unsigned short)0;
    }
    player_.x = (short)(player_.x + steer_ * (short)(player_.speed >> 8));
    curve = trk_curve[player_.segment];
    player_.x =
        (short)(player_.x -
                (short)((((curve * (short)(player_.speed >> 4)) >> 4) * tuning[0].drift) >> 8));
    if (player_.x > FAR_SIDE) {
        player_.x = FAR_SIDE;
    }
    if (player_.x < -FAR_SIDE) {
        player_.x = -FAR_SIDE;
    }
    if ((frame_ & 3) == 0 && steer_) {
        steer_ = (signed char)(steer_ + (steer_ > 0 ? -1 : 1));
    }
    score_ += player_.speed >> 9;

    hit_objects(hit);
    if (hit) {
        return;
    }
    left = advance(player_);
    if (player_.pos < 32 && left == TRK_SEGMENTS - 1) {
        next_object_ = 0;
    }
    if (left >= 0) {
        passed(left);
    }
}

/* Every fourth frame a rival decides how fast and in which lane to go: slower in curves, and it
 * looks at every other car for one close ahead in its lane. */
void World::decide(int index)
{
    Car &car = rivals_[index];
    unsigned short top = (unsigned short)(trk_car_speed[index] * 16u);
    short c = magnitude(trk_curve[car.segment]);
    int k;
    car.want = (unsigned short)(top - (unsigned short)((unsigned short)(c * (top >> 4)) / 25u));
    car.lane = lane_position(trk_car_lane[index]);
    for (k = 0; k <= rival_count_; ++k) {
        Car &other = k == rival_count_ ? player_ : rivals_[k];
        unsigned short d;
        short dx;
        if (&other == &car) {
            continue;
        }
        d = (unsigned short)(other.pos >= car.pos
                                 ? other.pos - car.pos
                                 : (unsigned short)(LAP_LENGTH - car.pos) + other.pos);
        dx = (short)(other.x - car.x);
        if (d > 0 && d < 112 && magnitude(dx) < 330) {
            if (other.speed < car.want) {
                car.want = other.speed;
            }
            car.lane = (short)(car.x + (dx > 0 ? -410 : 410));
            if (car.lane > 900) {
                car.lane = (short)(car.x - 410);
            }
            if (car.lane < -900) {
                car.lane = (short)(car.x + 410);
            }
        }
    }
}

void World::rivals_step()
{
    int i;
    for (i = 0; i < rival_count_; ++i) {
        Car &car = rivals_[i];
        unsigned short top;
        short others;
        if (((frame_ + i) & 3) == 0) {
            decide(i);
        }
        top = car.done ? (unsigned short)(car.want / 2) : car.want;
        if (car.speed < top) {
            car.speed = (unsigned short)(car.speed + 26 > top ? top : car.speed + 26);
        } else if (car.speed > top) {
            car.speed = (unsigned short)(car.speed > 70 ? car.speed - 70 : 0);
        }
        others = (short)(car.lane - car.x);
        car.x = (short)(car.x + (others > 9 ? 9 : others < -9 ? -9 : others));
        if (advance(car) == lap_segment_ && !car.done) {
            if (++car.lap >= TRK_LAPS) {
                car.lap = TRK_LAPS;
                car.done = 1;
            }
        }
    }
}

/* Rivals and the player bump into each other. */
void World::bump_step()
{
    int i;
    if (bump_) {
        --bump_;
    }
    for (i = 0; i < rival_count_; ++i) {
        unsigned short d = distance_to(rivals_[i].pos);
        short dx = (short)(rivals_[i].x - player_.x);
        if (d < 28 && magnitude(dx) < 240) {
            if (player_.speed > rivals_[i].speed) {
                player_.speed = (unsigned short)(rivals_[i].speed - rivals_[i].speed / 8);
            }
            player_.x = (short)(player_.x + (dx > 0 ? -100 : 100));
            if (!bump_) {
                bump_ = 12;
            }
        }
    }
}

void World::tick()
{
    ++frame_;
    if (message_time_ && --message_time_ == 0) {
        message_ = "";
    }
    if (state_ == OVER) {
        player_.speed = (unsigned short)(player_.speed > 40 ? player_.speed - 40 : 0);
        rivals_step();
        return;
    }
    if (state_ == COUNTING) {
        if (--count_ == 0) {
            state_ = RACING;
            say("GO!");
        }
        return;
    }
    rivals_step();
    drive();
    if (state_ == OVER) {
        return;
    }
    bump_step();
    if (++seconds_ >= FRAMES_PER_SECOND) {
        seconds_ = 0;
        if (--time_ <= 0) {
            time_ = 0;
            outcome_ = -1;
            state_ = OVER;
        }
    }
}

} // namespace race
