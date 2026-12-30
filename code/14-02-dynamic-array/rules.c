#include <stdio.h>

enum { TOTAL = 1000000 };

/* new capacity = old * factor / 10 + extra, so the factor 10 means "times 1" */
static void simulate(const char *name, long long factor, long long extra)
{
    long long capacity = 10;
    long long copied = 0;
    int moves = 0;

    for (long long count = 0; count < TOTAL; count++) {
        if (count == capacity) {
            capacity = capacity * factor / 10 + extra;
            copied += count;
            moves++;
        }
    }
    printf("%-12s %6d moves, %14lld copied, %7lld places empty\n",
           name, moves, copied, capacity - TOTAL);
}

int main(void)
{
    simulate("A: + 10", 10, 10);
    simulate("B: + 1000", 10, 1000);
    simulate("C: * 2", 20, 0);
    simulate("D: * 1.5", 15, 0);
    return 0;
}
