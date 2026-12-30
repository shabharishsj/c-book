#include <stdio.h>

int main(void)
{
    double radius = 0.0;

    printf("Radius in cm: ");
    if (scanf("%lf", &radius) != 1) {
        printf("Please type a number.\n");
        return 1;
    }

    printf("Area: %.2f square cm\n", 3.14159 * radius * radius);
    return 0;
}
