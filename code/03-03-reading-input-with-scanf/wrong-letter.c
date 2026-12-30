#include <stdio.h>

int main(void)
{
    double radius = 0.0;

    if (scanf("%f", &radius) != 1) {
        return 1;
    }
    printf("%f\n", radius);
    return 0;
}
