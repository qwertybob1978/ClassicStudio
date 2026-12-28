// Chapter 27: black box and white box tests of one function; run with coverage to see every branch taken.
#include "cpptest.hpp"

namespace
{

// Days in a month. 0 for a month that does not exist.
int days_in_month(int year, int month)
{
    if (month < 1 || month > 12) return 0;
    if (month == 2) {
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        return leap ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) return 30;
    return 31;
}

void black_box() // from the description alone: classes and edges
{
    CHECK_EQ(days_in_month(1999, 0), 0);
    CHECK_EQ(days_in_month(1999, 1), 31);
    CHECK_EQ(days_in_month(1999, 4), 30);
    CHECK_EQ(days_in_month(1999, 12), 31);
    CHECK_EQ(days_in_month(1999, 13), 0);
}

void white_box() // from the code: every condition both ways
{
    CHECK_EQ(days_in_month(1999, 2), 28);
    CHECK_EQ(days_in_month(1996, 2), 29);
    CHECK_EQ(days_in_month(1900, 2), 28);
    CHECK_EQ(days_in_month(2000, 2), 29);
}

} // namespace

int main()
{
    black_box();
    white_box();
    return cpptest::report();
}
