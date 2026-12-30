#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int checks = 0;
static int failures = 0;

static void check(int year, bool expected)
{
    checks++;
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
    check(1900, false);
    check(2100, false);
    printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
