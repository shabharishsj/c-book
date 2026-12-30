#include <stdio.h>

int main(void)
{
    double sum = 0.0;

    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    printf("%.17f\n", sum);
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    sum += 0.1;
    printf("%.17f\n", sum);
    printf("%.17f\n", 10 * 0.1);
    return 0;
}
