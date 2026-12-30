#include <stdbool.h>
#include <stdio.h>
#include <time.h>

/* Reads "2027-01-15". false if there is no such day. */
static bool parse_date(const char *text, struct tm *result)
{
    int year = 0;
    int month = 0;
    int day = 0;
    char rest = '\0';

    if (sscanf(text, "%4d-%2d-%2d%c", &year, &month, &day, &rest) != 3) {
        return false;
    }

    struct tm date = {
        .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
        .tm_hour = 12, .tm_isdst = -1
    };

    if (mktime(&date) == (time_t)-1 || date.tm_mday != day
        || date.tm_mon != month - 1) {
        return false;                   /* mktime had to tidy up */
    }
    *result = date;
    return true;
}

int main(void)
{
    const char *const samples[] = {
        "2027-01-15", "2028-02-29", "2027-02-29", "2027-13-01", "15.1.2027"
    };

    for (int i = 0; i < 5; i++) {
        struct tm date = {0};
        char day[16] = "";

        if (parse_date(samples[i], &date)) {
            strftime(day, sizeof day, "%A", &date);
        }
        printf("%-10s %s\n", samples[i], day[0] != '\0' ? day : "no such day");
    }
    return 0;
}
