#include <stdint.h>
#include <stdio.h>

int main(void)
{
    double d = 0.0;
    uintptr_t address = (uintptr_t)&d;
    double *back = (double *)address;

    printf("divisible by 8: %d\n", address % 8 == 0);
    printf("the same place: %d\n", back == &d);
    return 0;
}
