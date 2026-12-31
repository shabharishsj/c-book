#include <stdbool.h>
#include <stdio.h>

enum { ROUND = 300, EVERY = 370, LASTS = 80, PRESSES = 10 };

/* Is the button down at this time? */
static bool is_pressed(int ms)
{
    return ms / EVERY < PRESSES && ms % EVERY < LASTS;
}

int main(void)
{
    int seen = 0;

    for (int ms = 0; ms < EVERY * PRESSES; ms += ROUND) {
        if (is_pressed(ms)) {                   /* once in each round */
            seen++;
        }
    }
    printf("pressed %d times, seen %d times\n", PRESSES, seen);
    return 0;
}
