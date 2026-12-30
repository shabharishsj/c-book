#include <stdio.h>

void reset(int points)
{
    points = 0;
}

int main(void)
{
    int points = 42;

    reset(points);
    printf("%d\n", points);
    return 0;
}
