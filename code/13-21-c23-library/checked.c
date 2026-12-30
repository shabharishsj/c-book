#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int sum = 0;
    int8_t small = 0;
    unsigned int difference = 0;

    printf("%d", ckd_add(&sum, 2'000'000'000, 5));
    printf(" %d\n", sum);
    printf("%d\n", ckd_add(&sum, 2'000'000'000, 2'000'000'000));
    printf("%d\n", ckd_add(&small, 100, 100));
    printf("%d\n", ckd_sub(&difference, 3u, 5u));
    return 0;
}
