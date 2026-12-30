#include <stdio.h>

int seven(void)
{
    return 7;
}

int main(void)
{
    int numbers[3] = {10, 20, 30};
    int grid[2][2] = {{1, 2}, {8, 9}};

    int (*f)(void);
    int *p;
    int (*row)[2];
    const char *texts[2];
    int (*whole)[3];

    f = seven;
    p = numbers;
    row = grid;
    texts[0] = "a";
    texts[1] = "b";
    whole = &numbers;

    printf("%d %d %d %s ", f(), (*whole)[2], (*row)[1], texts[1]);
    row++;
    printf("%d\n", (*row)[1]);
    return p[0] - 10;
}
