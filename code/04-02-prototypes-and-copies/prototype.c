#include <stdio.h>

int square(int n);

int main(void)
{
    printf("%d\n", square(12));
    return 0;
}

int square(int n)
{
    return n * n;
}
