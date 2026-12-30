#include <stdio.h>

int main(void)
{
    int primes[] = {2, 3, 5, 7, 11, 13};
    size_t count = sizeof primes / sizeof primes[0];

    printf("%zu bytes in total\n", sizeof primes);
    printf("%zu bytes for each element\n", sizeof primes[0]);
    printf("%zu elements\n", count);

    for (size_t i = 0; i < count; i++) {
        printf("%d ", primes[i]);
    }
    printf("\n");
    return 0;
}
