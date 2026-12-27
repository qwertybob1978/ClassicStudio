/* The keys of Breakwater Ledger. */
#include "session.hpp"

namespace harbor
{

void Session::start(int scenario)
{
    company_.start(scenario);
    good_ = 0;
    destination_ = 1;
    notice_ = "TRADE AND FULFIL YOUR CONTRACT";
}

void Session::report(Outcome outcome, const char *success)
{
    acted_ = true;
    acted_ok_ = outcome == OK;
    switch (outcome) {
        case OK:
            notice_ = success;
            break;
        case NO_MONEY:
            notice_ = "INSUFFICIENT CASH";
            break;
        case NO_ROOM:
            notice_ = "ALREADY FULL";
            break;
        case NO_STOCK:
            notice_ = "NO MATCHING CARGO IN HOLD";
            break;
        case NO_FUEL:
            notice_ = "REFUEL BEFORE SAILING";
            break;
        case NO_HULL:
            notice_ = "REPAIR BEFORE SAILING";
            break;
        case SAME_PORT:
            notice_ = "CHECK CONTRACT DESTINATION";
            break;
        case FINISHED:
            notice_ = "PRESS 1 TO 4 FOR A NEW CHARTER";
            break;
    }
}

Result Session::key(int key, bool redraw, bool quit)
{
    Result result;
    int before = company_.finished();
    result.screen = Result::DRAW;
    result.sound = Result::SILENT;
    acted_ = false;
    if (redraw) {
        result.screen = Result::CLEAR_AND_DRAW;
    } else if (quit) {
        result.screen = Result::QUIT;
        return result;
    } else {
        switch (key) {
            case '1':
                start(0);
                break;
            case '2':
                start(1);
                break;
            case '3':
            case '4':
                if (key - '1' < scenario_count()) {
                    start(key - '1');
                }
                break;
            case 'g':
            case 'G':
                good_ = (good_ + 1) % GOODS;
                break;
            case 'd':
            case 'D':
                do {
                    destination_ = (destination_ + 1) % PORTS;
                } while (destination_ == company_.port());
                break;
            case 'b':
            case 'B':
                report(company_.buy(good_), "CARGO BOUGHT");
                break;
            case 's':
            case 'S':
                report(company_.sell(good_), "CARGO SOLD");
                break;
            case 'f':
            case 'F':
                report(company_.refuel(), "FUEL BOUGHT");
                break;
            case 'm':
            case 'M':
                report(company_.repair(), "HULL REPAIRED");
                break;
            case 'u':
            case 'U':
                report(company_.charter_hold(), "EXTRA HOLD CHARTERED");
                break;
            case 'l':
            case 'L':
                report(company_.deliver(), "CONTRACT CARGO DELIVERED");
                break;
            case 'v':
            case 'V':
                if (destination_ == company_.port()) {
                    break;
                }
                report(company_.sail(destination_), "ARRIVED AT PORT");
                if (destination_ == company_.port()) {
                    destination_ = (destination_ + 1) % PORTS;
                }
                break;
            case 'q':
            case 'Q':
                result.screen = Result::QUIT;
                return result;
            default:
                result.screen = Result::UNCHANGED;
                return result;
        }
    }
    if (!before && company_.finished() > 0) {
        result.sound = Result::CHARTER_DONE;
    } else if (acted_) {
        if (!acted_ok_) {
            result.sound = Result::ALERT;
        } else if (key == 'b' || key == 'B' || key == 's' || key == 'S') {
            result.sound = Result::COIN;
        } else if (key == 'v' || key == 'V') {
            result.sound = Result::SAIL;
        } else {
            result.sound = Result::CONFIRM;
        }
    }
    return result;
}

} // namespace harbor
