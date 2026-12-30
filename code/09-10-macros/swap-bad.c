#include <stdio.h>

#define SWAP(a, b) int t = a; a = b; b = t;

int main(void)
{
    int x = 1;
    int y = 2;

    if (x > y)
        SWAP(x, y)
    printf("%d %d\n", x, y);
    return 0;
}
