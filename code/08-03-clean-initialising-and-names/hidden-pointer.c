#include <stdio.h>

struct point {
    int x;
    int y;
};
typedef struct point *PointPtr;

static void show(const PointPtr p)
{
    p->x = 99;
    printf("%d %d\n", p->x, p->y);
}

int main(void)
{
    struct point p = {1, 2};

    show(&p);
    printf("%d\n", p.x);
    return 0;
}
