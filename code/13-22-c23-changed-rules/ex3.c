#include <stdio.h>

int apply(int (*function)(int), int value);
int twice(int x);

int main()
{
    printf("%d %d\n", twice(6), apply(twice, 12));
    return 0;
}

int apply(int (*function)(int), int value)
{
    return function(value);
}

int twice(int x)
{
    return x + x;
}
