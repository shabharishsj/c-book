#include <stdio.h>

void add(int *p, int amount)
{
    *p = *p + amount;
}

int main(void)
{
    int n = 1;

    add(&n, 5);
    add(&n, 100);
    printf("%d\n", n);
    return 0;
}
