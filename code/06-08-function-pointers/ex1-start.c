#include <stdio.h>

int plus_one(int x) { return x + 1; }
int twice(int x) { return 2 * x; }

int both(int (*f)(int), int (*g)(int), int x)
{
    return g(f(x));
}

int main(void)
{
    int (*h)(int) = twice;

    printf("%d\n", both(plus_one, twice, 5));
    printf("%d\n", both(h, plus_one, 5));
    h = plus_one;
    printf("%d\n", both(h, h, 5));
    return 0;
}
