#include <stdio.h>

double fahrenheit(double celsius)
{
    return celsius * 9.0 / 5.0 + 32.0;
}

int main(void)
{
    for (int c = -10; c <= 30; c += 20) {
        printf("%4d C = %5.1f F\n", c, fahrenheit(c));
    }
    return 0;
}
