#include <stdio.h>

#define PAIR(type) struct pair_##type { type a; type b; }

static PAIR(int) swapped(PAIR(int) p)
{
    return (PAIR(int)){p.b, p.a};
}

int main(void)
{
    PAIR(int) p = {3, 8};
    PAIR(int) q = swapped(p);

    printf("%d %d %zu\n", q.a, q.b, sizeof q);
    return 0;
}
