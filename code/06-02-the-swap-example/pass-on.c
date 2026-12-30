#include <stdio.h>

void add_one(int *p)
{
    *p = *p + 1;
}

void add_two(int *q)
{
    add_one(q);
    add_one(q);
}

int main(void)
{
    int n = 5;

    add_two(&n);
    printf("%d\n", n);
    return 0;
}
