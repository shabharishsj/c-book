#include <stdio.h>

int main(void)
{
    double length = 0.0;
    double width = 0.0;

    printf("Length and width: ");
    if (scanf("%lf %lf", &length, &width) != 2 || length <= 0.0 || width <= 0.0) {
        printf("Please type two numbers above 0.\n");
        return 1;
    }

    printf("Area:  %.1f\n", length * width);
    printf("Fence: %.1f\n", 2 * (length + width));
    return 0;
}
