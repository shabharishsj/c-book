#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    switch (month) {
    case 2:
        return is_leap(year) ? 29 : 28;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    default:
        return 31;
    }
}

bool is_valid_date(int day, int month, int year)
{
    if (year < 1 || month < 1 || month > 12) {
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

int main(void)
{
    int day = 0;
    int month = 0;
    int year = 0;

    printf("Day, month, year: ");
    if (scanf("%d %d %d", &day, &month, &year) != 3 || !is_valid_date(day, month, year)) {
        printf("There is no such date.\n");
        return 1;
    }
    printf("day %d of the year\n", day_of_year(day, month, year));
    return 0;
}
