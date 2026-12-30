#include <stdio.h>

void swap_any(void *a, void *b, size_t size)
{
    unsigned char *x = a;
    unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        unsigned char kept = x[i];

        x[i] = y[i];
        y[i] = kept;
    }
}

int main(void)
{
    double d1 = 1.5;
    double d2 = 2.5;
    const char *t1 = "left";
    const char *t2 = "right";
    int grid[2][3] = {{1, 2, 3}, {7, 8, 9}};

    swap_any(&d1, &d2, sizeof d1);
    swap_any(&t1, &t2, sizeof t1);
    swap_any(grid[0], grid[1], sizeof grid[0]);

    printf("%.1f %.1f\n", d1, d2);
    printf("%s %s\n", t1, t2);
    printf("%d %d %d\n", grid[0][0], grid[0][1], grid[0][2]);
    return 0;
}
