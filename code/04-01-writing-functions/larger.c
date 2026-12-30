#include <stdio.h>

int larger(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

int main(void)
{
    int best = larger(17, 42);
    printf("%d\n", best);
    printf("%d\n", larger(best, 100) + 1);
    return 0;
}
