#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { N = 8, RUNS = 1000 };

/* Insertion sort. Returns the number of moves. */
static int sort(int a[])
{
    int moves = 0;

    for (int i = 1; i < N; i++) {
        int value = a[i];
        int k = i;

        while (k > 0 && a[k - 1] > value) {
            a[k] = a[k - 1];
            k--;
            moves++;
        }
        a[k] = value;
    }
    return moves;
}

int main(void)
{
    const int reversed[N] = {8, 7, 6, 5, 4, 3, 2, 1};
    int a[N];
    int most = 0;
    long total = 0;

    srand(1);
    for (int run = 0; run < RUNS; run++) {
        for (int i = 0; i < N; i++) {
            a[i] = rand() % 1000;
        }

        int moves = sort(a);

        total += moves;
        most = moves > most ? moves : most;
    }
    printf("%d random tests: %.0f moves on average, at most %d\n", RUNS, (double)total / RUNS, most);
    memcpy(a, reversed, sizeof a);
    printf("in reverse order: %d moves\n", sort(a));
    return 0;
}
