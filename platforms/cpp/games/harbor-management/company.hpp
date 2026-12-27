#ifndef CMS_CPP_HARBOR_COMPANY_HPP
#define CMS_CPP_HARBOR_COMPANY_HPP

/* The rules of Breakwater Ledger, a coastal cargo business: one ship, four ports, three goods and a
 * contract with a deadline. The tables come from assets through harbor_data.h, which only
 * company.cpp includes. No screen, no keys. */

namespace harbor
{

const int PORTS = 4;
const int GOODS = 3;
const int MAX_HULL = 100;
const int TANK = 40;

/** What an order to the company led to. */
enum Outcome { OK, NO_MONEY, NO_ROOM, NO_STOCK, NO_FUEL, NO_HULL, SAME_PORT, FINISHED };

struct Voyage {
    unsigned char days, fuel, wear;
    unsigned short fees;
};

const char *good_name(int good);
const char *port_name(int port);
int scenario_count();

class Company
{
  public:
    void start(int scenario);
    /** 1 when the charter is complete, -1 when it has failed, 0 while it runs. */
    int finished() const;

    Outcome buy(int good);
    Outcome sell(int good);
    Outcome refuel()
    {
        return service(false);
    }
    Outcome repair()
    {
        return service(true);
    }
    Outcome charter_hold();
    Outcome deliver();
    Outcome sail(int destination);
    void forecast(int destination, Voyage &trip) const;

    unsigned buy_price(int good) const;
    unsigned sell_price(int good) const;
    /** What the good would sell for on arrival after a voyage of so many days. */
    unsigned arrival_price(int destination, int good, int days) const;
    unsigned cargo_used() const;
    unsigned fuel_price() const;

    const char *scenario_name() const;
    unsigned long cash_goal() const;
    unsigned deadline() const;
    int contract_port() const;
    int contract_good() const;
    unsigned contract_tons() const;
    unsigned contract_bonus() const;

    long cash() const
    {
        return cash_;
    }
    unsigned day() const
    {
        return day_;
    }
    int port() const
    {
        return port_;
    }
    unsigned fuel() const
    {
        return fuel_;
    }
    unsigned hull() const
    {
        return hull_;
    }
    unsigned capacity() const
    {
        return capacity_;
    }
    unsigned delivered() const
    {
        return delivered_;
    }
    unsigned cargo(int good) const
    {
        return cargo_[good];
    }

  private:
    Outcome service(bool hull);

    int scenario_;
    long cash_;
    unsigned short day_;
    unsigned char port_, fuel_, hull_, capacity_, delivered_;
    unsigned char cargo_[GOODS];
};

} // namespace harbor

#endif
