#include <assert.h>
#include <limits.h>
#include <stdio.h>

static_assert(sizeof(int) == 4, "the tests below are for 32 bits");

/* a + b, but never beyond the limits of int. */
static int add(int a, int b)
{
    if (b > 0 && a > INT_MAX - b) {
        return INT_MAX;
    }
    if (b < 0 && a < INT_MIN - b) {
        return INT_MIN;
    }
    return a + b;
}

int main(void)
{
    assert(add(2, 3) == 5);
    assert(add(INT_MAX, 0) == INT_MAX);
    assert(add(INT_MAX, 1) == INT_MAX);
    assert(add(INT_MAX - 5, 100) == INT_MAX);
    assert(add(INT_MIN, -1) == INT_MIN);
    assert(add(INT_MIN, INT_MIN) == INT_MIN);
    assert(add(INT_MIN, INT_MAX) == -1);
    printf("All tests passed.\n");
    return 0;
}
