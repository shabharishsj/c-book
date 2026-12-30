#include <stdio.h>

int main(void)
{
    double a = 1.0000000000000010;
    double b = 1.0000000000000000;

    printf("%.17f\n", a - b);
    printf("%.17f\n", 0.0000000000000010);
    return 0;
}
