/* Breakwater Ledger in character cells. */
#if !RETRO_GRAPHICS

#include <stdio.h>
#include <string.h>

extern "C" {
#include "retro_game.h"
}

#include "view.hpp"

namespace harbor
{

bool View::open(const char *title)
{
    return retro_open(title) != 0;
}

void View::clear()
{
    retro_clear();
    memset(screen_, 0, sizeof screen_);
}

void View::line(int row, const char *text)
{
    char padded[39];
    unsigned length = 0;
    unsigned previous = (unsigned)strlen(screen_[row]);
    unsigned n;
    while (*text && length < 38) {
        padded[length++] = *text++;
    }
    padded[length] = 0;
    if (strcmp(screen_[row], padded) == 0) {
        return;
    }
    memcpy(screen_[row], padded, length + 1);

    n = length;
    while (n < previous) {
        padded[n++] = ' ';
    }
    padded[n] = 0;
    retro_text(1, (unsigned char)row, padded);
}

void View::draw(const Session &session)
{
    char text[100];
    Voyage trip;
    const Company &company = session.company();
    int good = session.good();
    int destination = session.destination();
    int status = company.finished();
    company.forecast(destination, trip);

    line(0, "BREAKWATER LEDGER");
    sprintf(text, "%s  DAY %u/%u", company.scenario_name(), company.day(), company.deadline());
    line(1, text);
    sprintf(text, "%s  CASH %ld/%lu", port_name(company.port()), company.cash(),
            company.cash_goal());
    line(2, text);
    sprintf(text, "FUEL %u/%u  HULL %u  HOLD %u/%u", company.fuel(), (unsigned)TANK, company.hull(),
            company.cargo_used(), company.capacity());
    line(3, text);
    sprintf(text, "FUEL $%u/UNIT  REPAIR $3/POINT", company.fuel_price());
    line(4, text);
    sprintf(text, "%s: BUY %u SELL %u OWN %u", good_name(good), company.buy_price(good),
            company.sell_price(good), company.cargo(good));
    line(5, text);
    sprintf(text, "TO %s: %uD %uF %uH $%u", port_name(destination), (unsigned)trip.days,
            (unsigned)trip.fuel, (unsigned)trip.wear, (unsigned)trip.fees);
    line(6, text);
    sprintf(text, "%s %s %u/%u +$%u", port_name(company.contract_port()),
            good_name(company.contract_good()), company.delivered(), company.contract_tons(),
            company.contract_bonus());
    line(7, text);
    sprintf(text, "ARRIVAL %s SALE: %u", good_name(good),
            company.arrival_price(destination, good, trip.days));
    line(8, text);
    line(9, "G GOODS  B BUY  S SELL  L DELIVER");
    line(10, "D ROUTE  V SAIL  F FUEL  M REPAIR");
    line(11, "U HOLD $180  1/2 NEW GAME  Q QUIT");
    line(13, status > 0   ? "CHARTER COMPLETE!"
             : status < 0 ? "DEADLINE MISSED. 1/2 NEW GAME"
                          : session.notice());
}

} // namespace harbor

#endif
