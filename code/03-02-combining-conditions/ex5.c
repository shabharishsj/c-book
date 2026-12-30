#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int day = 28;
    int month = 2;
    int year = 2023;

    bool is_leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int days_in_month = 31;

    if (month == 4 || month == 6 || month == 9 || month == 11) {
        days_in_month = 30;
    } else if (month == 2) {
        days_in_month = is_leap ? 29 : 28;
    }

    printf("%02d.%02d.%d -> ", day, month, year);

    day++;
    if (day > days_in_month) {
        day = 1;
        month++;
    }
    if (month > 12) {
        month = 1;
        year++;
    }

    printf("%02d.%02d.%d\n", day, month, year);
    return 0;
}
