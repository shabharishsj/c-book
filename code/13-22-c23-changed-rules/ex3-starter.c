#include <stdio.h>

int apply();
int twice();

int main()
{
    printf("%d %d\n", twice(6), apply(twice, 12));
    return 0;
}

int apply(function, value)
    int (*function)();
    int value;
{
    return function(value);
}

int twice(x)
    int x;
{
    return x + x;
}
