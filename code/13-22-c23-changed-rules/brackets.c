#include <stdio.h>

int twice();

int main(void)
{
    printf("%d\n", twice(4));
    return 0;
}

int twice(int x)
{
    return 2 * x;
}
