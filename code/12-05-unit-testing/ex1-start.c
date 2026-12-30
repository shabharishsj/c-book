#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    return year % 4 == 0;
}

static int failures = 0;

static void check(int year, bool expected)
{
    if (is_leap(year) != expected) {
        printf("%d: wrong\n", year);
        failures++;
    }
}

int main(void)
{
    check(2023, false);
    check(2024, true);
    check(2000, true);
    check(2027, false);
    printf("%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
