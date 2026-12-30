#include <assert.h>
#include <math.h>
#include <stdio.h>

/* Rounds x to the nearest multiple of step: 21.3 in steps of 0.5 is 21.5. */
static double round_to(double x, double step)
{
    return round(x / step) * step;
}

/* How many boxes for this many things? per_box is at least 1. */
static long boxes(long things, long per_box)
{
    return (long)ceil((double)things / (double)per_box);
}

/* Brings any angle into the range from 0 up to, but not including, 360. */
static double compass(double degrees)
{
    double rest = fmod(degrees, 360.0);

    return rest < 0.0 ? rest + 360.0 : rest;
}

int main(void)
{
    assert(round_to(21.3, 0.5) == 21.5);
    assert(round_to(-21.3, 0.5) == -21.5);
    assert(round_to(1234.0, 100.0) == 1200.0);
    assert(boxes(0, 12) == 0);
    assert(boxes(12, 12) == 1);
    assert(boxes(13, 12) == 2);
    assert(compass(90.0) == 90.0);
    assert(compass(450.0) == 90.0);
    assert(compass(-30.0) == 330.0);
    assert(compass(-360.0) == 0.0);
    printf("All tests passed.\n");
    return 0;
}
