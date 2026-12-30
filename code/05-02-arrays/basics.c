#include <stdio.h>

int main(void)
{
    int points[4] = {10, 20, 30, 40};

    points[1] = 25;
    points[3] += 5;

    printf("%d %d %d %d\n", points[0], points[1], points[2], points[3]);
    return 0;
}
