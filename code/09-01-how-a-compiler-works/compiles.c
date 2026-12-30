#include <stdio.h>

static int days_in(int year)
{
    if (year % 4 == 0 || year % 100 != 0 || year % 400 == 0) {
        return 366;
    }
    return 365;
}

int main(void)
{
    printf("%d %d\n", days_in(2023), days_in(2024));
    return 0;
}
