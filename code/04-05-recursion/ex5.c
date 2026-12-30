#include <assert.h>
#include <stdio.h>

int ways(int stairs)
{
    if (stairs < 0) {
        return 0;
    }
    if (stairs == 0) {
        return 1;
    }
    return ways(stairs - 1) + ways(stairs - 2);
}

int ways_fast(int stairs)
{
    int before = 0;
    int current = 1;

    /* Invariant: current is the number of ways for i stairs */
    for (int i = 0; i < stairs; i++) {
        int next = before + current;
        before = current;
        current = next;
    }
    return current;
}

int main(void)
{
    for (int stairs = 1; stairs <= 20; stairs++) {
        assert(ways(stairs) == ways_fast(stairs));
    }
    printf("4 stairs: %d\n", ways_fast(4));
    printf("30 stairs: %d\n", ways_fast(30));
    printf("40 stairs: %d\n", ways_fast(40));
    return 0;
}
