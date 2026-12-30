#include <stdio.h>

inline int twice(int x)
{
    return 2 * x;
}

int main(void)
{
    printf("%d\n", twice(21));
    return 0;
}
