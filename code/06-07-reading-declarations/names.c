#include <stdio.h>

typedef int Row[4];
typedef int (*Operation)(int, int);

int add(int a, int b)
{
    return a + b;
}

int multiply(int a, int b)
{
    return a * b;
}

int main(void)
{
    Row grid[2] = {{1, 2, 3, 4}, {5, 6, 7, 8}};
    Row *second = &grid[1];
    Operation steps[2] = {add, multiply};

    printf("%d\n", (*second)[3]);
    printf("%d %d\n", steps[0](3, 4), steps[1](3, 4));
    return 0;
}
