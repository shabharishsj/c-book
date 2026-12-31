#include <stdio.h>
#include <string.h>

#define MAX_STEPS 60

static long calls;
static long long known[MAX_STEPS + 1];      /* 0: not known yet */

static long long slow_ways(int n)
{
    calls++;
    if (n <= 2) {
        return n;
    }
    if (n == 3) {
        return 4;
    }
    return slow_ways(n - 1) + slow_ways(n - 2) + slow_ways(n - 3);
}

static long long fast_ways(int n)
{
    calls++;
    if (n <= 2) {
        return n;
    }
    if (n == 3) {
        return 4;
    }
    if (known[n] == 0) {
        known[n] = fast_ways(n - 1) + fast_ways(n - 2) + fast_ways(n - 3);
    }
    return known[n];
}

int main(void)
{
    const int steps[] = {5, 20, 30};

    for (int i = 0; i < 3; i++) {
        calls = 0;

        long long ways = slow_ways(steps[i]);
        long slow_calls = calls;

        calls = 0;
        memset(known, 0, sizeof known);
        if (fast_ways(steps[i]) != ways) {
            printf("DIFFERENT\n");
            return 1;
        }
        printf("%2d: %lld ways, %ld calls, now %ld\n", steps[i], ways, slow_calls, calls);
    }
    calls = 0;
    memset(known, 0, sizeof known);

    long long ways = fast_ways(60);

    printf("60: %lld ways, now %ld calls\n", ways, calls);
    return 0;
}
