#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* A fair number from 0 to n - 1. n is from 1 to RAND_MAX. */
static int random_below(int n)
{
    assert(n > 0);

    unsigned total = (unsigned)RAND_MAX + 1u;       /* how many different ones */
    unsigned usable = total / (unsigned)n * (unsigned)n;
    unsigned r = 0;

    do {
        r = (unsigned)rand();
    } while (r >= usable);
    return (int)(r % (unsigned)n);
}

/* A fair number from low to high, both included. */
static int random_between(int low, int high)
{
    return low + random_below(high - low + 1);
}

int main(void)
{
    int count[7] = {0};

    srand(1);
    for (int i = 0; i < 60000; i++) {
        count[random_between(1, 6)]++;
    }
    for (int face = 1; face <= 6; face++) {         /* one star for 500 throws */
        printf("%d: %5d ", face, count[face]);
        for (int i = 0; i < count[face]; i += 500) {
            printf("*");
        }
        printf("\n");
    }
    return 0;
}
