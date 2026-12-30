#include <stdio.h>

int with_bonus(int points)
{
    points += 10;
    return points;
}

int main(void)
{
    int points = 42;

    with_bonus(points);
    printf("%d\n", points);

    points = with_bonus(points);
    printf("%d\n", points);
    return 0;
}
