#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct point {
    int x;
    int y;
};

struct rect {
    struct point min;
    struct point max;
};

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static int larger(int a, int b)
{
    return a > b ? a : b;
}

int rect_area(struct rect r)
{
    return (r.max.x - r.min.x) * (r.max.y - r.min.y);
}

bool rect_contains(struct rect r, struct point p)
{
    return p.x >= r.min.x && p.x <= r.max.x && p.y >= r.min.y && p.y <= r.max.y;
}

bool rect_overlap(struct rect a, struct rect b, struct rect *common)
{
    struct rect r = {
        .min = {larger(a.min.x, b.min.x), larger(a.min.y, b.min.y)},
        .max = {smaller(a.max.x, b.max.x), smaller(a.max.y, b.max.y)}
    };

    if (r.min.x >= r.max.x || r.min.y >= r.max.y) {
        return false;
    }
    *common = r;
    return true;
}

int main(void)
{
    struct rect a = {{0, 0}, {4, 3}};
    struct rect b = {{2, 1}, {6, 5}};
    struct rect far_away = {{5, 5}, {6, 6}};
    struct rect common = {{0, 0}, {0, 0}};

    assert(!rect_overlap(a, far_away, &common));

    printf("area %d\n", rect_area(a));
    printf("contains %d\n", rect_contains(a, (struct point){4, 3}));
    if (rect_overlap(a, b, &common)) {
        printf("common %d,%d to %d,%d\n",
               common.min.x, common.min.y, common.max.x, common.max.y);
    }
    return 0;
}
