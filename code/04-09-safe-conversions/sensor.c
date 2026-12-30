#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* Turns a measurement in degrees into tenths, limited to the range of the display. */
int16_t to_tenths(double celsius)
{
    const double lowest = -99.9;
    const double highest = 999.9;

    if (!(celsius >= lowest)) {
        celsius = lowest;
    } else if (celsius > highest) {
        celsius = highest;
    }

    double tenths = celsius * 10.0;
    return (int16_t)(tenths < 0.0 ? tenths - 0.5 : tenths + 0.5);
}

int main(void)
{
    assert(to_tenths(21.46) == 215);
    assert(to_tenths(-3.14) == -31);
    assert(to_tenths(0.0) == 0);
    assert(to_tenths(1e300) == 9999);
    assert(to_tenths(-1e300) == -999);

    printf("%d\n", to_tenths(36.6));
    return 0;
}
