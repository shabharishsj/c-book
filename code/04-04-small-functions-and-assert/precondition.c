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

int main(void)
{
    int total = 0;

    for (int month = 0; month <= 12; month++) {
        total += days_in_month(month, 2023);
    }
    printf("%d days\n", total);
    return 0;
}
