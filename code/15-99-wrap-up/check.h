#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

static inline void check_report(int ok, const char *file, int line)
{
    check_count++;
    if (!ok) {
        check_failures++;
        printf("%s:%d: FAILED: ", file, line);
    }
}

/* Is the condition true? */
#define CHECK(condition) \
    do { \
        int ok_ = (condition) ? 1 : 0; \
        check_report(ok_, __FILE__, __LINE__); \
        if (!ok_) { \
            printf("%s\n", #condition); \
        } \
    } while (0)

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_report(want_ == got_, __FILE__, __LINE__); \
        if (want_ != got_) { \
            printf("%s is %lld, expected %lld\n", #actual, got_, want_); \
        } \
    } while (0)

/* At the end of main: return check_result("name"); */
static inline int check_result(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
