#include <stdio.h>

/* Prints how many minutes of a film are left. */
int main(void)
{
    int film_minutes = 90;
    int watched_minutes = 15;
    int minutes_left = film_minutes - watched_minutes;

    printf("%d\n", minutes_left);
    return 0;
}
