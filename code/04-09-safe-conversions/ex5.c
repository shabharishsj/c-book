#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int16_t limit_to_int16(double value)
{
    if (value >= INT16_MAX) {
        return INT16_MAX;
    }
    if (value <= INT16_MIN) {
        return INT16_MIN;
    }
    if (value < 0.0) {
        return (int16_t)(value - 0.5);
    }
    if (value >= 0.0) {
        return (int16_t)(value + 0.5);
    }
    return 0;
}

void test_limit(void)
{
    double zero = 0.0;

    assert(limit_to_int16(0.0) == 0);
    assert(limit_to_int16(2.5) == 3);
    assert(limit_to_int16(-2.5) == -3);
    assert(limit_to_int16(32766.4) == 32766);
    assert(limit_to_int16(32767.0) == 32767);
    assert(limit_to_int16(1e300) == 32767);
    assert(limit_to_int16(-32767.9) == -32768);
    assert(limit_to_int16(-1e300) == -32768);
    assert(limit_to_int16(0.0 / zero) == 0);
}

int main(void)
{
    int limited_since = 0;

    test_limit();
    for (int second = 1; second <= 36; second++) {
        double speed = second * 1000.7;

        if (speed > INT16_MAX && limited_since == 0) {
            limited_since = second;
        }
        if (second >= 30) {
            printf("%d s: %.1f -> %d\n", second, speed, limit_to_int16(speed));
        }
    }
    printf("limited since second %d\n", limited_since);
    return 0;
}
