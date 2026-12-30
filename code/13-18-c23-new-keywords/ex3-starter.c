#include <stdio.h>

typedef enum { false, true } bool;

static bool is_leap(int year)
{
    if (year % 400 == 0) {
        return true;
    }
    return year % 4 == 0 && year % 100 != 0;
}

int main(void)
{
    printf("%d %d %d\n", is_leap(1900), is_leap(2000), is_leap(2024));
    return 0;
}
