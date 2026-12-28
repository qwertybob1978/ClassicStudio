// Chapter 5: information hiding, const correctness and boundary values.
#include "cpptest.hpp"

namespace
{

// The volume is kept as a step 0..10; callers see percent.
class Volume
{
  public:
    enum { STEPS = 10 };

    Volume() : step_(5)
    {
    }
    int percent() const
    {
        return step_ * (100 / STEPS);
    }
    // Refuses a value outside 0..100 and keeps the old one.
    bool set_percent(int percent)
    {
        if (percent < 0 || percent > 100) return false;
        step_ = (percent + 5) / (100 / STEPS);
        return true;
    }

  private:
    int step_;
};

int shown(const Volume &volume) // a const reference can call const members only
{
    return volume.percent();
}

void boundaries()
{
    Volume volume;
    CHECK(!volume.set_percent(-1));
    CHECK_EQ(shown(volume), 50);
    CHECK(volume.set_percent(0));
    CHECK_EQ(shown(volume), 0);
    CHECK(volume.set_percent(100));
    CHECK_EQ(shown(volume), 100);
    CHECK(!volume.set_percent(101));
    CHECK(volume.set_percent(44));
    CHECK_EQ(shown(volume), 40);
    CHECK(volume.set_percent(45));
    CHECK_EQ(shown(volume), 50);
}

} // namespace

int main()
{
    boundaries();
    return cpptest::report();
}
