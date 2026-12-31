#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

static int check_count = 0;
static int check_failures = 0;

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_count++; \
        if (want_ != got_) { \
            check_failures++; \
            printf("%s:%d: %s is %lld, expected %lld\n", \
                   __FILE__, __LINE__, #actual, got_, want_); \
        } \
    } while (0)

/* Are the two texts equal? */
#define CHECK_TEXT(expected, actual) \
    do { \
        const char *want_ = (expected); \
        const char *got_ = (actual); \
        check_count++; \
        if (strcmp(want_, got_) != 0) { \
            check_failures++; \
            printf("%s:%d: %s is \"%s\", expected \"%s\"\n", \
                   __FILE__, __LINE__, #actual, got_, want_); \
        } \
    } while (0)

/* At the end of main: return check_result("name"); */
static inline int check_result(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
