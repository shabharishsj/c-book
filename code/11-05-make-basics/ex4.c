#include <stdio.h>

#include "ex4-power.h"

int main(void)
{
    for (long i = 1; i <= 4; i++) {
        printf("%ld %ld %ld\n", i, square(i), cube(i));
    }
    return 0;
}
