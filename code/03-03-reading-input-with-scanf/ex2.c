#include <stdio.h>

int main(void)
{
    double celsius = 0.0;

    printf("Celsius: ");
    if (scanf("%lf", &celsius) != 1) {
        printf("Not a number.\n");
        return 1;
    }

    printf("Fahrenheit: %.1f\n", celsius * 9.0 / 5.0 + 32.0);
    return 0;
}
