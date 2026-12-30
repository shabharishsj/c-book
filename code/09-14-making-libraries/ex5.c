#include <stdio.h>
#include "ex5-convert.h"

static double to_fahrenheit(double c)
{
    return c * 9.0 / 5.0 + 32.0;
}

static void show(double value, const char *from, const char *to)
{
    double result = 0.0;

    if (convert(value, from, to, &result)) {
        printf("%.1f %s = %.1f %s\n", value, from, result, to);
    } else {
        printf("%s to %s: unknown\n", from, to);
    }
}

int main(void)
{
    show(10.0, "km", "mile");
    show(10.0, "mile", "km");
    show(25.0, "C", "F");
    if (!convert_add("C", "F", to_fahrenheit)) {
        return 1;
    }
    show(25.0, "C", "F");
    printf("%s\n", convert_add("km", "mile", to_fahrenheit) ? "added" : "refused");
    return 0;
}
