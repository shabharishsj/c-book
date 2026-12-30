#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    assert(month >= 1 && month <= 12);

    if (month == 2) {
        return is_leap(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

bool is_valid_date(int day, int month, int year)
{
    if (month < 1 || month > 12) {
        return false;
    }
    return day >= 1 && day <= days_in_month(month, year);
}

int day_of_year(int day, int month, int year)
{
    int total = day;

    for (int m = 1; m < month; m++) {
        total += days_in_month(m, year);
    }
    return total;
}

int days_since_2001(int day, int month, int year)
{
    int days = 0;

    assert(year >= 2001);
    for (int y = 2001; y < year; y++) {
        days += is_leap(y) ? 366 : 365;
    }
    return days + day_of_year(day, month, year) - 1;
}

int weekday(int day, int month, int year)
{
    return days_since_2001(day, month, year) % 7 + 1;
}

void test_weekday(void)
{
    assert(days_since_2001(1, 1, 2001) == 0);
    assert(days_since_2001(1, 1, 2002) == 365);
    assert(weekday(1, 1, 2001) == 1);
    assert(weekday(7, 1, 2001) == 7);
    assert(weekday(29, 2, 2024) == 4);
    assert(weekday(31, 12, 2026) == 4);
}

int main(void)
{
    int day = 0;
    int month = 0;
    int year = 0;

    test_weekday();

    printf("Day, month, year: ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 || year < 2001 || year > 9999
        || !is_valid_date(day, month, year)) {
        printf("Not possible.\n");
        return 1;
    }
    printf("weekday %d\n", weekday(day, month, year));
    return 0;
}
