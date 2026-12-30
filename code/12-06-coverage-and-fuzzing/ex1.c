#include <stdio.h>

enum { PLACES = 3 };

static int hits[PLACES];

static int sign(int x)
{
    hits[0]++;
    if (x < 0) {
        hits[1]++;
        return -1;
    }
    hits[2]++;
    return x > 0;
}

int main(void)
{
    int covered = 0;

    sign(5);
    sign(7);
    sign(-3);
    sign(0);
    for (int i = 0; i < PLACES; i++) {
        if (hits[i] > 0) {
            printf("place %d: %d\n", i, hits[i]);
            covered++;
        } else {
            printf("place %d: NEVER\n", i);
        }
    }
    printf("%d of %d places covered\n", covered, PLACES);
    return 0;
}
