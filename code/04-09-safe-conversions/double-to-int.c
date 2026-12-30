#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

/* Is the value inside the range of an int? */
bool fits_int(double value)
{
    return value > INT_MIN - 1.0 && value < INT_MAX + 1.0;
}

int main(void)
{
    assert(fits_int(0.0));
    assert(fits_int(2147483647.0));
    assert(fits_int(2147483647.9));
    assert(!fits_int(2147483648.0));
    assert(!fits_int(3e10));
    assert(!fits_int(-3e10));

    double speed = 3e10;
    if (fits_int(speed)) {
        printf("%d\n", (int)speed);
    } else {
        printf("too large: %.0f\n", speed);
    }
    return 0;
}
