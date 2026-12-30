#include <stdio.h>

/* Celsius to Fahrenheit. */
static double convert(double celsius)
{
    return celsius * 5 / 9 + 32;
}

int main(void)
{
    printf("%.1f\n", convert(100.0));
    return 0;
}
