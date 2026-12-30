#include <stdio.h>

int main(void)
{
    int points = 10;

    points += 5;
    points *= 2;
    points++;
    points %= 7;
    points--;

    printf("%d\n", points);
    return 0;
}
