#include <assert.h>
#include <fenv.h>
#include <stdbool.h>
#include <stdio.h>

enum { TROUBLE = FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW };

static bool mean_ratio(const double *a, const double *b, int count, double *result)
{
    volatile double total = 0.0;        /* volatile: really calculate it */

    feclearexcept(TROUBLE);
    for (int i = 0; i < count; i++) {
        total += a[i] / b[i];
    }

    double mean = total / count;

    if (fetestexcept(TROUBLE) != 0) {
        return false;
    }
    *result = mean;
    return true;
}

int main(void)
{
    const double a[] = {1.0, 9.0, 1e300};
    const double b[] = {2.0, 6.0, 1e-300};
    const double c[] = {1.0, 0.0, 1.0};
    double r = -1.0;

    assert(mean_ratio(a, b, 2, &r) && r == 1.0);
    assert(!mean_ratio(a, c, 2, &r) && r == 1.0);
    assert(!mean_ratio(a, b, 3, &r) && r == 1.0);
    assert(mean_ratio(a, b, 2, &r) && r == 1.0);
    printf("All tests passed.\n");
    return 0;
}
