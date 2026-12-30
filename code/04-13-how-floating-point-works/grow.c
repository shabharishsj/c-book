#include <stdio.h>

int main(void)
{
    float sum_f = 0.0F;
    double sum_d = 0.0;

    for (int i = 0; i < 1000000; i++) {
        sum_f += 0.1F;
        sum_d += 0.1;
    }
    printf("float:  %.6f\n", sum_f);
    printf("double: %.6f\n", sum_d);
    printf("better: %.6f\n", 1000000 * 0.1);
    return 0;
}
