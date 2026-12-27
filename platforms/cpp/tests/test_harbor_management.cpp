/* The rules of Breakwater Ledger, on the PC. */
#include "check.hpp"
#include "company.hpp"
#include "session.hpp"

using namespace harbor;

static void test_trading_and_the_hold()
{
    Company company;
    long cash;
    unsigned price;
    int i;
    company.start(0);
    cash = company.cash();
    price = company.buy_price(0);
    CHECK(company.sell(0) == NO_STOCK);
    CHECK(company.buy(0) == OK);
    CHECK(company.cash() == cash - (long)price);
    CHECK(company.cargo(0) == 1);
    for (i = 1; i < 12; ++i) {
        company.buy(0);
    }
    CHECK(company.cargo_used() == 12);
    CHECK(company.buy(0) == NO_ROOM);
    CHECK(company.sell(0) == OK);
    CHECK(company.cargo_used() == 11);
}

static void test_the_ship()
{
    Company company;
    Voyage trip;
    company.start(0);
    CHECK(company.repair() == NO_ROOM);
    CHECK(company.deliver() == SAME_PORT);
    CHECK(company.sail(company.port()) == SAME_PORT);
    company.forecast(1, trip);
    CHECK(company.sail(1) == OK);
    CHECK(company.port() == 1);
    CHECK(company.day() == 1u + trip.days);
    CHECK(company.fuel() == 18u - trip.fuel);
    CHECK(company.hull() == 100u - trip.wear);
    CHECK(company.refuel() == OK);
    CHECK(company.charter_hold() == OK);
    CHECK(company.charter_hold() == NO_ROOM);
    CHECK(company.capacity() == 20);
}

static void test_the_deadline_ends_the_charter()
{
    Company company;
    int i;
    company.start(1);
    for (i = 0; i < 100 && !company.finished(); ++i) {
        /* grain from the first port to the second pays for the voyages */
        while (company.port() == 0 && company.buy(0) == OK) {
        }
        while (company.port() == 1 && company.sell(0) == OK) {
        }
        company.refuel();
        company.repair();
        company.sail(company.port() == 1 ? 0 : 1);
    }
    CHECK(company.finished() == -1);
    CHECK(company.buy(0) == FINISHED);
}

static void test_the_keys()
{
    Session session;
    session.start(0);
    CHECK(session.key('z', false, false).screen == Result::UNCHANGED);
    CHECK(session.key('b', false, false).sound == Result::COIN);
    CHECK(session.key('m', false, false).sound == Result::ALERT);
    CHECK(session.key('d', false, false).sound == Result::SILENT);
    CHECK(session.destination() == 2);
    CHECK(session.key('v', false, false).screen == Result::DRAW);
    CHECK(session.destination() != session.company().port());
    CHECK(session.key('q', false, false).screen == Result::QUIT);
}

int main()
{
    test_trading_and_the_hold();
    test_the_ship();
    test_the_deadline_ends_the_charter();
    test_the_keys();
    return check_report();
}
