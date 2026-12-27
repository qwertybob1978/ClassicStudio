/* The rules of Breakwater Ledger. */
#include "company.hpp"

#include "harbor_data.h"

#if GOODS_COUNT != 3 || PORTS_COUNT != 4 || MARKET_COUNT != 12 || ROUTES_COUNT != 16 ||            \
    SCENARIOS_COUNT < 2
#error Breakwater Ledger requires 3 goods, 4 ports, 12 market rows, 16 routes and at least 2 scenarios
#endif

namespace harbor
{

const char *good_name(int good)
{
    return goods[good].name;
}

const char *port_name(int port)
{
    return ports[port].name;
}

int scenario_count()
{
    return SCENARIOS_COUNT;
}

void Company::start(int scenario)
{
    int i;
    scenario_ = scenario;
    cash_ = (long)scenarios[scenario].opening_cash;
    day_ = 1;
    port_ = 0;
    fuel_ = 18;
    hull_ = MAX_HULL;
    capacity_ = 12;
    delivered_ = 0;
    for (i = 0; i < GOODS; ++i) {
        cargo_[i] = 0;
    }
}

int Company::finished() const
{
    if (cash_ >= (long)cash_goal() && delivered_ == contract_tons() && day_ <= deadline()) {
        return 1;
    }
    if (day_ > deadline() || cash_ < 0) {
        return -1;
    }
    return 0;
}

unsigned Company::cargo_used() const
{
    unsigned used = 0;
    int i;
    for (i = 0; i < GOODS; ++i) {
        used += cargo_[i];
    }
    return used;
}

unsigned Company::buy_price(int good) const
{
    return market[port_ * GOODS + good].buy + (day_ + good) % 4;
}

unsigned Company::sell_price(int good) const
{
    return market[port_ * GOODS + good].sell + (day_ + good) % 4;
}

unsigned Company::arrival_price(int destination, int good, int days) const
{
    return market[destination * GOODS + good].sell + (day_ + days + good) % 4;
}

unsigned Company::fuel_price() const
{
    return ports[port_].fuel_price;
}

const char *Company::scenario_name() const
{
    return scenarios[scenario_].name;
}

unsigned long Company::cash_goal() const
{
    return scenarios[scenario_].cash_goal;
}

unsigned Company::deadline() const
{
    return scenarios[scenario_].deadline;
}

int Company::contract_port() const
{
    return scenarios[scenario_].contract_port;
}

int Company::contract_good() const
{
    return scenarios[scenario_].contract_good;
}

unsigned Company::contract_tons() const
{
    return scenarios[scenario_].contract_tons;
}

unsigned Company::contract_bonus() const
{
    return scenarios[scenario_].contract_bonus;
}

Outcome Company::buy(int good)
{
    unsigned price = buy_price(good);
    if (finished()) {
        return FINISHED;
    }
    if (cargo_used() >= capacity_) {
        return NO_ROOM;
    }
    if (cash_ < (long)price) {
        return NO_MONEY;
    }
    cash_ -= price;
    ++cargo_[good];
    return OK;
}

Outcome Company::sell(int good)
{
    if (finished()) {
        return FINISHED;
    }
    if (!cargo_[good]) {
        return NO_STOCK;
    }
    --cargo_[good];
    cash_ += sell_price(good);
    return OK;
}

Outcome Company::service(bool repairing)
{
    unsigned char &level = repairing ? hull_ : fuel_;
    unsigned limit = repairing ? MAX_HULL : TANK;
    unsigned amount = repairing ? 12 : 5;
    unsigned unit_price = repairing ? 3 : fuel_price();
    unsigned price;
    if (finished()) {
        return FINISHED;
    }
    if (level == limit) {
        return NO_ROOM;
    }
    if (amount > limit - level) {
        amount = limit - level;
    }
    price = amount * unit_price;
    if (cash_ < (long)price) {
        return NO_MONEY;
    }
    cash_ -= price;
    level = (unsigned char)(level + amount);
    return OK;
}

Outcome Company::charter_hold()
{
    if (finished()) {
        return FINISHED;
    }
    if (capacity_ == 20) {
        return NO_ROOM;
    }
    if (cash_ < 180) {
        return NO_MONEY;
    }
    cash_ -= 180;
    capacity_ = 20;
    return OK;
}

Outcome Company::deliver()
{
    int good = contract_good();
    if (finished()) {
        return FINISHED;
    }
    if (port_ != contract_port() || delivered_ == contract_tons()) {
        return SAME_PORT;
    }
    if (!cargo_[good]) {
        return NO_STOCK;
    }
    --cargo_[good];
    ++delivered_;
    cash_ += sell_price(good) + contract_bonus();
    return OK;
}

void Company::forecast(int destination, Voyage &trip) const
{
    unsigned distance = routes[port_ * PORTS + destination].days;
    unsigned swell = (day_ + destination * 2) % 5 == 0;
    trip.days = (unsigned char)(distance + swell);
    trip.fuel = (unsigned char)(distance * 3 + swell * 2);
    trip.wear = (unsigned char)(distance * 4 + swell * 7);
    trip.fees = (unsigned short)(8 + 5 * trip.days);
}

Outcome Company::sail(int destination)
{
    Voyage trip;
    if (finished()) {
        return FINISHED;
    }
    if (destination == port_) {
        return SAME_PORT;
    }
    forecast(destination, trip);
    if (fuel_ < trip.fuel) {
        return NO_FUEL;
    }
    if (hull_ <= trip.wear) {
        return NO_HULL;
    }
    if (cash_ < (long)trip.fees) {
        return NO_MONEY;
    }
    day_ = (unsigned short)(day_ + trip.days);
    fuel_ = (unsigned char)(fuel_ - trip.fuel);
    hull_ = (unsigned char)(hull_ - trip.wear);
    cash_ -= trip.fees;
    port_ = (unsigned char)destination;
    return OK;
}

} // namespace harbor
