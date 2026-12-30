#include <stdio.h>

#include "ex4-temperature.h"

int main(void)
{
    for (int celsius = -10; celsius <= 30; celsius += 10) {
        printf("%.1f C = %.1f F\n", (double)celsius, to_fahrenheit(celsius));
    }
    return 0;
}
