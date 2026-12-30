#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

/* Is it hour:minute now, on a day from Monday to Friday? */
static bool is_due(const struct tm *now, int hour, int minute)
{
    return now->tm_wday >= 1 && now->tm_wday <= 5
           && now->tm_hour == hour && now->tm_min == minute;
}

/* Moves *date to noon of the next day. All members are right afterwards. */
static void next_day(struct tm *date)
{
    date->tm_mday++;
    date->tm_hour = 12;
    date->tm_min = 0;
    date->tm_sec = 0;
    date->tm_isdst = -1;
    mktime(date);
}

int main(void)
{
    /* Thursday, 31 December 2026 */
    struct tm date = {
        .tm_year = 126, .tm_mon = 11, .tm_mday = 31, .tm_wday = 4,
        .tm_hour = 7, .tm_min = 30
    };

    assert(is_due(&date, 7, 30));
    assert(!is_due(&date, 7, 31));
    next_day(&date);
    assert(date.tm_year == 127 && date.tm_mon == 0 && date.tm_mday == 1);
    assert(date.tm_wday == 5 && is_due(&date, 12, 0));
    next_day(&date);
    assert(date.tm_wday == 6 && !is_due(&date, 12, 0));
    next_day(&date);
    assert(date.tm_wday == 0 && !is_due(&date, 12, 0));
    printf("All tests passed.\n");
    return 0;
}
