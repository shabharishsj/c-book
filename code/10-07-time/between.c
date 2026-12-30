#include <math.h>
#include <stdio.h>
#include <time.h>

static time_t noon(int year, int month, int day)
{
    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = 12, .tm_isdst = -1
    };

    return mktime(&date);
}

static long days_between(time_t from, time_t to)
{
    return lround(difftime(to, from) / (24.0 * 60.0 * 60.0));
}

int main(void)
{
    printf("%ld\n", days_between(noon(2027, 1, 15), noon(2027, 12, 25)));
    printf("%ld\n", days_between(noon(2028, 2, 1), noon(2028, 3, 1)));
    return 0;
}
