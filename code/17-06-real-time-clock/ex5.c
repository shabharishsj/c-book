#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct date {
    int year;
    int month;
    int day;
};

static int days_in_month(int year, int month)
{
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    /* From 2000 to 2099, every fourth year is a leap year. */
    return days[month - 1] + (month == 2 && year % 4 == 0);
}

static void next_day(struct date *d)
{
    d->day++;
    if (d->day > days_in_month(d->year, d->month)) {
        d->day = 1;
        d->month++;
        if (d->month > 12) {
            d->month = 1;
            d->year++;
        }
    }
}

/* 0 for Monday to 6 for Sunday. */
static int weekday(struct date d)
{
    int days = d.day - 3;                       /* 3 January 2000 was a Monday */

    for (int y = 2000; y < d.year; y++) {
        days += 365 + (y % 4 == 0);
    }
    for (int m = 1; m < d.month; m++) {
        days += days_in_month(d.year, m);
    }
    return (days + 7) % 7;
}

static bool parse_days(const char *text, bool chosen[7])
{
    for (const char *c = text; *c != '\0'; c++) {
        if (*c < '1' || *c > '7' || chosen[*c - '1']) {
            return false;
        }
        chosen[*c - '1'] = true;
    }
    return *text != '\0';
}

int main(int argc, char *argv[])
{
    static const char *const names[7] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"
    };
    struct date d = {0};
    bool chosen[7] = {false};
    int hour = 0;
    int minute = 0;
    int ring_hour = 0;
    int ring_minute = 0;
    char rest = 0;

    if (argc != 4
        || sscanf(argv[1], "%4d-%2d-%2d %2d:%2d%c", &d.year, &d.month, &d.day, &hour, &minute,
                  &rest) != 5
        || sscanf(argv[2], "%2d:%2d%c", &ring_hour, &ring_minute, &rest) != 2
        || d.year < 2000 || d.year > 2099 || d.month < 1 || d.month > 12 || d.day < 1
        || d.day > days_in_month(d.year, d.month) || hour < 0 || hour > 23 || minute < 0
        || minute > 59 || ring_hour < 0 || ring_hour > 23 || ring_minute < 0
        || ring_minute > 59 || !parse_days(argv[3], chosen)) {
        fprintf(stderr, "Usage: ex5 \"YYYY-MM-DD HH:MM\" HH:MM DAYS\n");
        return 2;
    }

    int wait = ring_hour * 60 + ring_minute - (hour * 60 + minute);     /* in minutes */

    while (wait <= 0 || !chosen[weekday(d)]) {
        next_day(&d);
        wait += 24 * 60;
    }
    printf("%s, %d-%02d-%02d %02d:%02d, in %d days %d h %d min\n", names[weekday(d)], d.year,
           d.month, d.day, ring_hour, ring_minute, wait / 1440, wait / 60 % 24, wait % 60);
    return 0;
}
