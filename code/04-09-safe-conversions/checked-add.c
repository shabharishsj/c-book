#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool can_add(int a, int b)
{
    if (b > 0) {
        return a <= INT_MAX - b;
    }
    return a >= INT_MIN - b;
}

int main(void)
{
    assert(can_add(INT_MAX, 0));
    assert(!can_add(INT_MAX, 1));
    assert(can_add(INT_MAX, -1));
    assert(!can_add(INT_MIN, -1));
    assert(can_add(INT_MIN, INT_MAX));
    printf("All tests passed.\n");
    return 0;
}
