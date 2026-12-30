#include <stdio.h>

#define SWAP_INT(a, b)     \
    do {                   \
        int swap_t = (a);  \
        (a) = (b);         \
        (b) = swap_t;      \
    } while (0)

int main(void)
{
    int x = 9;
    int y = 2;

    if (x > y)
        SWAP_INT(x, y);
    else
        printf("already in order\n");
    printf("%d %d\n", x, y);
    return 0;
}
