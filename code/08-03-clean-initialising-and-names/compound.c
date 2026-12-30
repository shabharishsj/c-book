#include <stdio.h>

struct point {
    int x;
    int y;
};

static void draw_line(struct point from, struct point to)
{
    printf("line from %d,%d to %d,%d\n", from.x, from.y, to.x, to.y);
}

int main(void)
{
    struct point p = {1, 1};

    draw_line(p, (struct point){.x = 5, .y = 3});
    p = (struct point){0};
    draw_line(p, (struct point){2, 2});
    return 0;
}
