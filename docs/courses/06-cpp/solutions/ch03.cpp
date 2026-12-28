// Chapter 3: a class, and tests for it.
#include "cpptest.hpp"

namespace
{

class Counter
{
  public:
    Counter() : value_(0), limit_(999)
    {
    }
    int value() const
    {
        return value_;
    }
    void press()
    {
        if (value_ < limit_) ++value_;
    }
    // Exercise: go back by one, never below zero.
    void undo()
    {
        if (value_ > 0) --value_;
    }
    void reset()
    {
        value_ = 0;
    }

  private:
    int value_;
    int limit_;
};

void starts_at_zero()
{
    Counter counter; // an object on the stack
    CHECK_EQ(counter.value(), 0);
}

void counts_and_goes_back()
{
    Counter counter;
    counter.press();
    counter.press();
    counter.undo();
    CHECK_EQ(counter.value(), 1);
    counter.undo();
    counter.undo();
    CHECK_EQ(counter.value(), 0);
}

void stops_at_999()
{
    Counter counter;
    for (int i = 0; i < 1500; ++i) counter.press();
    CHECK_EQ(counter.value(), 999);
    counter.reset();
    CHECK_EQ(counter.value(), 0);
}

} // namespace

int main()
{
    starts_at_zero();
    counts_and_goes_back();
    stops_at_999();
    return cpptest::report();
}
