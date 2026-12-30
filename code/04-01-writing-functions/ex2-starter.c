#include <stdio.h>

double fahrenheit(double celsius)
{
    return celsius;
}

int main(void)
{
    for (int c = -10; c <= 30; c += 20) {
        printf("%4d C = %5.1f F\n", c, fahrenheit(c));
    }
    return 0;
}
