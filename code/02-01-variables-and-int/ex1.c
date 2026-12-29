#include <stdio.h>

int main(void)
{
    int lives = 3;
    int points = 10;

    points = points + 5;
    lives = lives - 1;
    points = points + lives;
    lives = lives - 1;

    printf("lives: %d\n", lives);
    printf("points: %d\n", points);
    return 0;
}
