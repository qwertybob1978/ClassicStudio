/* The rules of Touchline Cup. */
#include "match.hpp"

#include "touchline_data.h"

#if CLUBS_COUNT != 2 || ROSTER_COUNT != 6 || MATCHES_COUNT != 1
#error Touchline Cup needs two clubs, six players and one match configuration
#endif

namespace
{

int distance(int x, int y, int other_x, int other_y)
{
    int dx = x - other_x, dy = y - other_y;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

int apart(const touchline::Position &a, const touchline::Position &b)
{
    return distance(a.x, a.y, b.x, b.y);
}

} // namespace

namespace touchline
{

const char *club_name(int side)
{
    return clubs[side].name;
}

const char *athlete_name(int player)
{
    return roster[player].name;
}

int match_turns()
{
    return matches[0].turns;
}

int Match::occupant(int x, int y) const
{
    int i;
    for (i = 0; i < PLAYERS; ++i) {
        if (position_[i].x == x && position_[i].y == y) {
            return i;
        }
    }
    return -1;
}

bool Match::move_athlete(int player, int x, int y)
{
    if (x < 1 || x >= FIELD_W - 1 || y < 1 || y >= FIELD_H - 1 ||
        distance(x, y, position_[player].x, position_[player].y) != 1 || occupant(x, y) >= 0) {
        return false;
    }
    position_[player].x = (unsigned char)x;
    position_[player].y = (unsigned char)y;
    return true;
}

void Match::kickoff(int side)
{
    position_[0].x = (unsigned char)(side == PLAYER ? 7 : 5);
    position_[0].y = 4;
    position_[1].x = 5;
    position_[1].y = 6;
    position_[2].x = 1;
    position_[2].y = 4;
    position_[3].x = (unsigned char)(side == RIVAL ? 7 : 10);
    position_[3].y = 4;
    position_[4].x = 10;
    position_[4].y = 2;
    position_[5].x = FIELD_W - 2;
    position_[5].y = 4;
    holder_ = (unsigned char)(side * TEAM_SIZE);
    selected_ = 0;
    aim_ = 4;
}

void Match::reset()
{
    elapsed_ = 0;
    score_[0] = score_[1] = 0;
    kickoff(PLAYER);
    report_ = "KICKOFF. ATTACK THE RIGHT GOAL";
}

bool Match::over() const
{
    return elapsed_ >= matches[0].turns;
}

bool Match::step(int dx, int dy)
{
    if (!move_athlete(selected_, position_[selected_].x + dx, position_[selected_].y + dy)) {
        report_ = "THAT SQUARE IS BLOCKED";
        return false;
    }
    report_ = "PLAYER MOVED";
    return true;
}

bool Match::try_tackle(int challenger)
{
    int previous = holder_;
    if (side_of(challenger) == side_of(holder_) ||
        apart(position_[challenger], position_[holder_]) != 1) {
        return false;
    }
    if (roster[challenger].tackle + elapsed_ % 3 >= roster[previous].control + 1u) {
        holder_ = (unsigned char)challenger;
        report_ = side_of(challenger) == PLAYER ? "YOU WON THE BALL" : "RIVAL WON THE BALL";
    } else {
        report_ = "CARRIER SHIELDED THE BALL";
    }
    return true;
}

bool Match::tackle()
{
    if (!try_tackle(selected_)) {
        report_ = "MOVE BESIDE THE RIVAL CARRIER";
        return false;
    }
    return true;
}

bool Match::pass()
{
    int target, i;
    if (holder_ != selected_) {
        report_ = "SELECT THE BALL CARRIER FIRST";
        return false;
    }
    target = 1 - selected_;
    /* A defender within reach of both ends can cut out a short pass. */
    for (i = TEAM_SIZE; i < PLAYERS; ++i) {
        if (apart(position_[i], position_[holder_]) <= 2 &&
            apart(position_[i], position_[target]) <= 2) {
            holder_ = (unsigned char)i;
            report_ = "PASS INTERCEPTED";
            return true;
        }
    }
    holder_ = selected_ = (unsigned char)target;
    report_ = "PASS COMPLETED";
    return true;
}

int Match::goal_distance(int shooter) const
{
    return side_of(shooter) == PLAYER ? FIELD_W - 1 - position_[shooter].x : position_[shooter].x;
}

int Match::try_shot(int shooter, int lane)
{
    int team = side_of(shooter);
    int defender = keeper(1 - team);
    int range = goal_distance(shooter);
    int power, save;
    if (holder_ != shooter || range > 6) {
        return 0;
    }
    power = roster[shooter].shot + 6 - range;
    save = roster[defender].keeping + (position_[defender].y == lane ? 3 : 0);
    if (power > save) {
        ++score_[team];
        kickoff(1 - team);
        report_ = team == PLAYER ? "GOAL FOR YOUR CLUB!" : "RIVAL SCORED";
        return 2;
    }
    holder_ = (unsigned char)defender;
    report_ = team == PLAYER ? "RIVAL KEEPER SAVED" : "YOUR KEEPER SAVED";
    return 1;
}

int Match::shoot()
{
    int result = try_shot(selected_, aim_);
    if (!result) {
        report_ = "TAKE THE BALL WITHIN SIX OF GOAL";
    }
    return result;
}

void Match::wait()
{
    if (holder_ == keeper(PLAYER)) {
        holder_ = selected_;
        report_ = "YOUR KEEPER DISTRIBUTED";
    } else {
        report_ = "YOU HELD POSITION";
    }
}

void Match::change_aim(int by)
{
    if (aim_ + by >= 3 && aim_ + by <= 5) {
        aim_ = (unsigned char)(aim_ + by);
    }
}

void Match::approach(int player, int x, int y)
{
    int dx = x == position_[player].x ? 0 : x > position_[player].x ? 1 : -1;
    int dy = y == position_[player].y ? 0 : y > position_[player].y ? 1 : -1;
    if (!dx || !move_athlete(player, position_[player].x + dx, position_[player].y)) {
        if (dy) {
            move_athlete(player, position_[player].x, position_[player].y + dy);
        }
    }
}

void Match::keeper_track(int side)
{
    int player = keeper(side);
    int y = position_[holder_].y;
    if (holder_ == player) {
        return;
    }
    if (y < 3) {
        y = 3;
    }
    if (y > 5) {
        y = 5;
    }
    approach(player, position_[player].x, y);
}

void Match::rival_turn()
{
    int press = TEAM_SIZE;
    if (holder_ == keeper(RIVAL)) {
        holder_ = TEAM_SIZE;
        report_ = "RIVAL KEEPER DISTRIBUTED";
        return;
    }
    if (side_of(holder_) == RIVAL) {
        int lane = position_[keeper(PLAYER)].y == 3 ? 5 : 3;
        if (goal_distance(holder_) <= roster[holder_].shoot_range) {
            try_shot(holder_, lane);
        } else {
            approach(holder_, 2, 4);
        }
        return;
    }
    if (apart(position_[press + 1], position_[holder_]) <
        apart(position_[press], position_[holder_])) {
        ++press;
    }
    if (!try_tackle(press)) {
        approach(press, position_[holder_].x, position_[holder_].y);
    }
}

void Match::advance(bool goal)
{
    ++elapsed_;
    if (!goal && !over()) {
        keeper_track(PLAYER);
        keeper_track(RIVAL);
        rival_turn();
    }
}

} // namespace touchline
