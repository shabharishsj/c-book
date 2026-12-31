/* BROKEN - do not copy: an average cannot prove that a deadline is kept. */
#include <stdio.h>

enum { RUNS = 100, DEADLINE = 10 };

int main(void)
{
    int total = 0;

    for (int i = 0; i < RUNS; i++) {
        int response = i == 70 ? 60 : 2;        /* one run is slow */

        total += response;
    }
    printf("average %.2f ms: %s\n", (double)total / RUNS, total <= DEADLINE * RUNS ? "ok" : "LATE");
    return 0;
}
