#include <stdio.h>

int main(void)
{
    unsigned int fine = 1U << 31;
    int wrong = 1 << 32;

    printf("%u %d\n", fine, wrong);
    return 0;
}
