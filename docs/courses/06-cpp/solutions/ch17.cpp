// Chapter 17: model and view. The models of two PanelsPP examples, tested without a window.
#include "calculator.hpp"
#include "cpptest.hpp"
#include "temperature.hpp"

namespace
{

void press(calculator::Calculator &machine, const char *keys)
{
    while (*keys) machine.press(*keys++);
}

void temperatures()
{
    temperature::Temperature value(100);
    CHECK_EQ(value.fahrenheit_tenths(), 2120);
    CHECK_EQ(value.kelvin(), 373);
    value.set_celsius(500);
    CHECK_EQ(value.celsius(), temperature::Temperature::HIGHEST);
    value.set_celsius(-500);
    CHECK_EQ(value.celsius(), temperature::Temperature::LOWEST);
}

void sums()
{
    calculator::Calculator machine;
    press(machine, "12+30=");
    CHECK_EQ(machine.display(), 42);
    press(machine, "C7*6=");
    CHECK_EQ(machine.display(), 42);
}

} // namespace

int main()
{
    temperatures();
    sums();
    return cpptest::report();
}
