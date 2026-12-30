#include <stdio.h>
#include <stdlib.h>

static int compare_ints(const void *a, const void *b)
{
    const int *x = a;
    const int *y = b;

    return (*x > *y) - (*x < *y);
}

int main(void)
{
    const int primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29};
    size_t count = sizeof primes / sizeof primes[0];

    for (int n = 13; n <= 15; n += 2) {
        const int *found = bsearch(&n, primes, count, sizeof primes[0],
                                   compare_ints);

        if (found != NULL) {
            printf("%d is at index %td\n", n, found - primes);
        } else {
            printf("%d is not in the list\n", n);
        }
    }
    return 0;
}
