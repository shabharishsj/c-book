#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { PLAYERS = 4 };

static int best(const int points[])
{
    int top;

    for (int i = 0; i <= PLAYERS; i++) {
        if (points[i] > top) {
            top = points[i];
        }
    }
    return top;
}

/* Adds, but never more than INT_MAX. */
static int add_points(int old, int more)
{
    if (old + more < old) {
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
    printf("flag: %u\n", (unsigned int)(1 << 31));
    memcpy(ranking, ranking + 4, strlen(ranking + 4) + 1);  /* Ada leaves */
    printf("ranking: %s\n", ranking);
    return 0;
}
