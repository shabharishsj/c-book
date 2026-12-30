#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int x;
    int y;
} Point;

typedef int Compare(const void *, const void *);

static int by_x(const void *a, const void *b)
{
    const Point *p = a;
    const Point *q = b;

    return (p->x > q->x) - (p->x < q->x);
}

static void sort_points(Point *points, size_t count, Compare *compare)
{
    qsort(points, count, sizeof *points, compare);
}

int main(void)
{
    Point points[] = {{5, 1}, {2, 8}, {3, 3}};

    sort_points(points, 3, by_x);
    for (int i = 0; i < 3; i++) {
        printf("(%d, %d) ", points[i].x, points[i].y);
    }
    printf("\n");
    return 0;
}
