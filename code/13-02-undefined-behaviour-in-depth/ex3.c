#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { PLAYERS = 4 };

static int best(const int points[])
{
    int top = points[0];

    for (int i = 1; i < PLAYERS; i++) {
        if (points[i] > top) {
            top = points[i];
        }
    }
    return top;
}

/* Adds, but never more than INT_MAX. more must not be negative. */
static int add_points(int old, int more)
{
    if (old > INT_MAX - more) {
        return INT_MAX;
    }
    return old + more;
}

int main(void)
{
    int points[PLAYERS] = {120, 75, 300, 90};
    char ranking[] = "ADA BEN CLEO";

    printf("best: %d\n", best(points));
    printf("full: %d\n", add_points(INT_MAX - 10, 50));
    printf("flag: %u\n", 1U << 31);
    memmove(ranking, ranking + 4, strlen(ranking + 4) + 1); /* Ada leaves */
    printf("ranking: %s\n", ranking);
    return 0;
}
