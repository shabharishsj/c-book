#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* All three: store the result and return true, or return false in case of overflow. */
static bool add(int a, int b, int *result)
{
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) {
        return false;
    }
    *result = a + b;
    return true;
}

static bool negate(int a, int *result)
{
    if (a == INT_MIN) {
        return false;
    }
    *result = -a;
    return true;
}

static bool divide(int a, int b, int *result)
{
    if (b == 0 || (a == INT_MIN && b == -1)) {
        return false;
    }
    *result = a / b;
    return true;
}

int main(void)
{
    int r = 0;

    assert(add(2, 3, &r) && r == 5);
    assert(add(INT_MAX, 0, &r) && r == INT_MAX);
    assert(!add(INT_MAX, 1, &r));
    assert(!add(INT_MIN, -1, &r));
    assert(add(INT_MIN, INT_MAX, &r) && r == -1);
    assert(negate(5, &r) && r == -5);
    assert(!negate(INT_MIN, &r));
    assert(divide(-7, 2, &r) && r == -3);
    assert(!divide(1, 0, &r));
    assert(!divide(INT_MIN, -1, &r));
    printf("All tests passed.\n");
    return 0;
}
