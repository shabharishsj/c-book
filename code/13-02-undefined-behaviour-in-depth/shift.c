#include <stdio.h>

int main(void)
{
    volatile int n = 32;

    printf("%d\n", 1 << n);
    return 0;
}
