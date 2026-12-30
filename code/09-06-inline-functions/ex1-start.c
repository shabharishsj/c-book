#include <stdio.h>

static inline int square_plus(int x, int plus)
{
    x = x * x;
    return x + plus;
}

int main(void)
{
    int x = 3;
    int y = square_plus(x + 1, 2);

    printf("%d %d\n", x, y);
    return 0;
}
