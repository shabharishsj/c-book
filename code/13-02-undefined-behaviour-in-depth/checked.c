#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* All three return true if it fits. If not, they return false, and
   leave *result as it is. */

static bool add(int a, int b, int *result)
{
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) {
        return false;
    }
    *result = a + b;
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

static bool multiply(int a, int b, int *result)
{
    long long wide = (long long)a * b;          /* always has room */

    _Static_assert(sizeof(long long) >= 2 * sizeof(int), "wide is not wide enough");
    if (wide < INT_MIN || wide > INT_MAX) {
        return false;
    }
    *result = (int)wide;
    return true;
}

int main(void)
{
    int r = 0;

    printf("%d\n", add(INT_MAX, 1, &r));
    printf("%d\n", add(INT_MAX, -1, &r));
    printf("%d\n", divide(INT_MIN, -1, &r));
    printf("%d\n", multiply(100000, 100000, &r));
    return 0;
}
