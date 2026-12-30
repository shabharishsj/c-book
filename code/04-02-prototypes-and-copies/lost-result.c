#include <stdio.h>

int doubled(int n)
{
    return n * 2;
}

int main(void)
{
    int width = 21;

    doubled(width);
    printf("%d\n", width);
    return 0;
}
