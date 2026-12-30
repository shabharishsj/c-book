#include <stdio.h>

int set_both(int *restrict a, int *restrict b);

int main(void)
{
    int x = 0;

    printf("%d\n", set_both(&x, &x));
    return 0;
}
