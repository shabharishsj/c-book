#include <stdio.h>

int main(void)
{
    int month = 4;
    int days = 0;

    switch (month) {
    case 4:
    case 6:
    case 9:
    case 11:
        days = 30;
        break;
    case 2:
        days = 28;    // or 29 in a leap year
        break;
    default:
        days = 31;
        break;
    }

    printf("%d days\n", days);
    return 0;
}
