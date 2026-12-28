// The unit test framework of the course: chapter 3 builds it up. No global objects, no library beyond stdio.
#ifndef CMS_COURSE_CPPTEST_HPP
#define CMS_COURSE_CPPTEST_HPP

#include <stdio.h>
#include <string.h>

namespace cpptest
{

// The counts. A function with a static local avoids a global object and needs no .cpp file.
struct Totals {
    int checks;
    int failures;
};

inline Totals &totals()
{
    static Totals all = {0, 0};
    return all;
}

inline void check(bool passed, const char *what, const char *file, int line)
{
    totals().checks++;
    if (!passed) {
        totals().failures++;
        printf("%s:%d: failed: %s\n", file, line, what);
    }
}

inline void check_long(long actual, long expected, const char *what, const char *file, int line)
{
    check(actual == expected, what, file, line);
    if (actual != expected) printf("    got %ld, wanted %ld\n", actual, expected);
}

// The exit code of the test program: 0 when every check passed.
inline int report()
{
    printf("%d checks, %d failed\n", totals().checks, totals().failures);
    return totals().failures == 0 ? 0 : 1;
}

} // namespace cpptest

#define CHECK(condition) cpptest::check((condition), #condition, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    cpptest::check_long((actual), (expected), #actual " == " #expected, __FILE__, __LINE__)
#define CHECK_TEXT(actual, expected) \
    cpptest::check(strcmp((actual), (expected)) == 0, #actual " is " #expected, __FILE__, __LINE__)

#endif
