#include <stdio.h>

#define PAIR(type) struct pair_##type { type a; type b; }

static PAIR(double) swapped(PAIR(double) p)
{
    return (PAIR(double)){p.b, p.a};
}

int main(void)
{
    PAIR(double) p = {1.5, 2.5};
    PAIR(double) q = swapped(p);

    printf("%.1f %.1f %zu\n", q.a, q.b, sizeof q);
    return 0;
}
