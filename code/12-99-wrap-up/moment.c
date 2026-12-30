#include <stdio.h>
#include "moment.h"

bool moment_parse(const char *text, time_t *result)
{
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    char rest = '\0';

    if (sscanf(text, "%4d-%2d-%2d %2d:%2d%c",
               &year, &month, &day, &hour, &minute, &rest) != 5) {
        return false;
    }

    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = hour, .tm_min = minute, .tm_isdst = -1
    };
    time_t when = mktime(&date);

    if (when == (time_t)-1 || date.tm_mday != day || date.tm_mon != month - 1
        || date.tm_hour != hour || date.tm_min != minute) {
        return false;                   /* mktime had to tidy up */
    }
    *result = when;
    return true;
}

void moment_format(char *out, size_t size, const char *format, time_t when)
{
    const struct tm *local = localtime(&when);

    if (local == NULL || strftime(out, size, format, local) == 0) {
        snprintf(out, size, "?");
    }
}

int moment_hour(time_t when)
{
    const struct tm *local = localtime(&when);

    return local == NULL ? 0 : local->tm_hour;
}
