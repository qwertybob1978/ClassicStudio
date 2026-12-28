// Chapter 14: state and strategy.
#include "cpptest.hpp"

namespace
{

enum Event { COIN, PUSH };

// State as a table of transitions: right for two states. With behaviour per state, make classes.
class Turnstile
{
  public:
    enum State { LOCKED, OPEN };

    Turnstile() : state_(LOCKED), passed_(0)
    {
    }
    State state() const
    {
        return state_;
    }
    int passed() const
    {
        return passed_;
    }
    void handle(Event event)
    {
        if (state_ == LOCKED && event == COIN) {
            state_ = OPEN;
        } else if (state_ == OPEN && event == PUSH) {
            state_ = LOCKED;
            ++passed_;
        }
    }

  private:
    State state_;
    int passed_;
};

// Strategy: how a price is worked out is an object that can be swapped.
class Pricing
{
  public:
    virtual ~Pricing()
    {
    }
    virtual int price(int base) const = 0;
};

class FullPrice : public Pricing
{
  public:
    virtual int price(int base) const
    {
        return base;
    }
};

class HalfPrice : public Pricing
{
  public:
    virtual int price(int base) const
    {
        return base / 2;
    }
};

int ticket(const Pricing &pricing)
{
    return pricing.price(300);
}

void every_state_and_event()
{
    Turnstile gate;
    gate.handle(PUSH); // locked, push
    CHECK_EQ(gate.state(), Turnstile::LOCKED);
    gate.handle(COIN); // locked, coin
    CHECK_EQ(gate.state(), Turnstile::OPEN);
    gate.handle(COIN); // open, coin
    CHECK_EQ(gate.state(), Turnstile::OPEN);
    gate.handle(PUSH); // open, push
    CHECK_EQ(gate.state(), Turnstile::LOCKED);
    CHECK_EQ(gate.passed(), 1);
    CHECK_EQ(ticket(FullPrice()), 300);
    CHECK_EQ(ticket(HalfPrice()), 150);
}

} // namespace

int main()
{
    every_state_and_event();
    return cpptest::report();
}
