#include <stdio.h>

static inline int clamp(int x, int low, int high)
{
    return x < low ? low : x > high ? high : x;
}

int main(void)
{
    printf("%d %d %d\n", clamp(-5, 0, 100), clamp(42, 0, 100), clamp(500, 0, 100));
    return 0;
}
