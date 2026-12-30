#include <stdbool.h>
#include <stdio.h>

static bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int days_in_month(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12 || year < 1583) {
        return 0;
    }
    if (month == 2 && is_leap(year)) {
        return 29;
    }
    return days[month - 1];
}

int main(void)
{
    static const struct {
        int year;
        int month;
        int expected;
    } cases[] = {
        {2027, 1, 31}, {2027, 4, 30}, {2027, 12, 31}, {2027, 2, 28},
        {2028, 2, 29}, {2100, 2, 28}, {2000, 2, 29}, {2027, 0, 0},
        {2027, 13, 0}, {1582, 5, 0}, {1583, 5, 31},
    };
    int count = (int)(sizeof cases / sizeof cases[0]);
    int failures = 0;

    for (int i = 0; i < count; i++) {
        int got = days_in_month(cases[i].year, cases[i].month);

        if (got != cases[i].expected) {
            printf("%d-%02d: %d, expected %d\n", cases[i].year, cases[i].month,
                   got, cases[i].expected);
            failures++;
        }
    }
    printf("%d checks, %d failed\n", count, failures);
    return failures == 0 ? 0 : 1;
}
