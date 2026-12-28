// Chapter 1: the first C++ program, built with no warnings.
#include "cpptest.hpp"

namespace
{

const int PENCE_PER_POUND = 100; // const instead of #define

int pence(int pounds, int rest)
{
    return pounds * PENCE_PER_POUND + rest;
}

} // namespace

int main()
{
    for (int i = 0; i < 3; ++i) { // the loop variable lives only in the loop
        printf("line %d\n", i + 1);
    }
    CHECK_EQ(pence(2, 5), 205);
    CHECK_EQ(pence(0, 0), 0);
    return cpptest::report();
}
