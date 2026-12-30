#include <stdio.h>

struct pair {
    int a;
    int b;
};

struct pair turn(struct pair p)
{
    int kept = p.a;

    p.a = p.b;
    p.b = kept;
    return p;
}

void add_one(struct pair *p)
{
    p->a++;
    p->b++;
}

int main(void)
{
    struct pair x = {1, 5};
    struct pair y = turn(x);

    add_one(&y);
    printf("%d %d\n", x.a, x.b);
    printf("%d %d\n", y.a, y.b);
    return 0;
}
