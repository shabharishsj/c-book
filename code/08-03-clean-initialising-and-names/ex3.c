#include <stdio.h>

struct point {
    int x;
    int y;
};

typedef struct circle {
    struct point centre;
    int radius;
} Circle;

static void show(const Circle *c)
{
    printf("circle at %d,%d radius %d\n", c->centre.x, c->centre.y, c->radius);
}

int main(void)
{
    Circle c = {.centre = {.x = 3, .y = 4}, .radius = 5};

    show(&c);
    c.centre = (struct point){0};
    show(&c);
    return 0;
}
