#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

double magnitude(double x)
{
    return x < 0.0 ? -x : x;
}

/* May the two differ by a millionth of the larger one? */
bool nearly_equal(double a, double b)
{
    double larger = magnitude(a) > magnitude(b) ? magnitude(a) : magnitude(b);

    return magnitude(a - b) <= larger * 0.000001;
}

int main(void)
{
    assert(nearly_equal(0.1 + 0.2, 0.3));
    assert(nearly_equal(4.0e16, 4.0e16 + 1000.0));
    assert(!nearly_equal(4.0e-10, 5.0e-10));
    assert(!nearly_equal(100.0, 101.0));
    assert(nearly_equal(0.0, 0.0));
    printf("All tests passed.\n");
    return 0;
}
