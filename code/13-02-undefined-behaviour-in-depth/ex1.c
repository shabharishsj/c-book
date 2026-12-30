#include <limits.h>
#include <stdio.h>

static int middle(int a, int b)
{
    return a + (b - a) / 2;
}

int main(void)
{
    printf("%d\n", middle(2, 8));
    printf("%d\n", middle(7, 8));
    printf("%d\n", middle(INT_MAX - 2, INT_MAX));
    return 0;
}
