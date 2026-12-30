#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int days_in_month(int month, int year)
{
    switch (month) {
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    case 2:
        return is_leap(year) ? 29 : 28;
    default:
        break;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    return 31;
}

int main(void)
{
    int month = 0;
    int year = 0;

    printf("Month and year: ");
    if (scanf("%d %d", &month, &year) != 2 || days_in_month(month, year) == 0) {
        printf("Wrong input.\n");
        return 1;
    }

    printf("%d days\n", days_in_month(month, year));
    return 0;
}
