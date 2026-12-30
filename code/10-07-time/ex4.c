#include <stdbool.h>
#include <stdio.h>
#include <time.h>

static bool make_date(int year, int month, int day, struct tm *result)
{
    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = 12, .tm_isdst = -1
    };

    if (mktime(&date) == (time_t)-1 || date.tm_mday != day
        || date.tm_mon != month - 1) {
        return false;
    }
    *result = date;
    return true;
}

int main(int argc, char *argv[])
{
    int year = 0;
    int month = 0;
    int day = 0;
    char rest = '\0';
    struct tm date = {0};
    struct tm last = {0};

    if (argc != 2
        || sscanf(argv[1], "%4d-%2d-%2d%c", &year, &month, &day, &rest) != 3
        || year < 1970 || !make_date(year, month, day, &date)
        || !make_date(year, 12, 31, &last)) {
        fprintf(stderr, "Usage: ex4 YYYY-MM-DD\n");
        return 2;
    }

    char text[40] = "";

    strftime(text, sizeof text, "%F is a %A.", &date);
    printf("%s\n", text);
    printf("%d days are left in %d.\n", last.tm_yday - date.tm_yday, year);
    return 0;
}
