#ifndef CMS_PP_CHECK_HPP
#define CMS_PP_CHECK_HPP

/* A unit test framework in a few lines: CHECK counts, check_report says how it went. */

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

static void check_that(bool passed, const char *what, const char *file, int line)
{
    ++check_count;
    if (!passed) {
        ++check_failures;
        printf("%s:%d: failed: %s\n", file, line, what);
    }
}

#define CHECK(condition) check_that((condition), #condition, __FILE__, __LINE__)
#define CHECK_TEXT(actual, expected)                                                               \
    check_that(strcmp((actual), (expected)) == 0, #actual " is " #expected, __FILE__, __LINE__)

static int check_report()
{
    printf("%d checks, %d failed\n", check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
