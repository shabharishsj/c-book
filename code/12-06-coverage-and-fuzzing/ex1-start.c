#include <stdio.h>

static int hits[3];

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
    sign(5);
    sign(7);
    for (int i = 0; i < 3; i++) {
        printf("place %d: %d\n", i, hits[i]);
    }
    return 0;
}
