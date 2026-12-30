#include <stdio.h>

#define SWAP(a, b)             \
    do {                       \
        typeof(a) swap_t = (a); \
        (a) = (b);             \
        (b) = swap_t;          \
    } while (0)

struct point {
    int x;
    int y;
};

int main(void)
{
    double low = 9.5;
    double high = 1.5;
    struct point here = {1, 2};
    struct point there = {8, 9};

    SWAP(low, high);
    SWAP(here, there);
    printf("%.1f %.1f\n", low, high);
    printf("%d %d\n", here.x, there.x);
    return 0;
}
