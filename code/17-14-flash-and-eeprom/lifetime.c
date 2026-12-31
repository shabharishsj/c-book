#include <stdio.h>

static void show(const char *what, double cycles, double places, double per_day)
{
    double years = cycles * places / per_day / 365;

    printf("%-34s %9.2f years\n", what, years);
}

int main(void)
{
    show("flash, 1 place, once per minute", 10000, 1, 24 * 60);
    show("EEPROM, 1 place, once per minute", 100000, 1, 24 * 60);
    show("flash, 1 place, 5 times per day", 10000, 1, 5);
    show("flash, 100 places, once per minute", 10000, 100, 24 * 60);
    return 0;
}
