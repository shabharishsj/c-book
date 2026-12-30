#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int year = 1900;

    bool is_leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

    printf("%d: %d\n", year, is_leap);
    return 0;
}
