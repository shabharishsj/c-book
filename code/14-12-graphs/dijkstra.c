#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

enum { TOWNS = 5 };

/* Kilometres, 0: no road */
static const int roads[TOWNS][TOWNS] = {
    {0, 4, 1, 0, 0},
    {4, 0, 2, 5, 0},
    {1, 2, 0, 8, 10},
    {0, 5, 8, 0, 2},
    {0, 0, 10, 2, 0},
};

int main(void)
{
    int distance[TOWNS];
    bool finished[TOWNS] = {false};

    for (int t = 0; t < TOWNS; t++) {
        distance[t] = INT_MAX;
    }
    distance[0] = 0;
    for (int round = 0; round < TOWNS; round++) {
        int here = -1;

        for (int t = 0; t < TOWNS; t++) {
            if (!finished[t] && (here < 0 || distance[t] < distance[here])) {
                here = t;
            }
        }
        if (distance[here] == INT_MAX) {
            break;                          /* the rest cannot be reached */
        }
        finished[here] = true;
        for (int t = 0; t < TOWNS; t++) {
            if (roads[here][t] > 0 && distance[here] + roads[here][t] < distance[t]) {
                distance[t] = distance[here] + roads[here][t];
            }
        }
    }
    for (int t = 0; t < TOWNS; t++) {
        printf("%d ", distance[t]);
    }
    printf("\n");
    return 0;
}
