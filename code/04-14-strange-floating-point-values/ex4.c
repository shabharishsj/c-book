#include <assert.h>
#include <math.h>
#include <stdio.h>

double speed(double km, double hours)
{
    if (isfinite(km) && isfinite(hours) && km >= 0.0 && hours > 0.0) {
        return km / hours;
    }
    return NAN;
}

void test_speed(void)
{
    assert(speed(150.0, 2.5) == 60.0);
    assert(speed(0.0, 1.0) == 0.0);
    assert(isnan(speed(10.0, 0.0)));
    assert(isnan(speed(-1.0, 1.0)));
    assert(isnan(speed(INFINITY, 1.0)));
    assert(isnan(speed(1.0, NAN)));
}

int main(void)
{
    double km = 0.0;
    double hours = 0.0;

    test_speed();

    printf("Distance and time: ");
    if (scanf("%lf %lf", &km, &hours) != 2 || !isfinite(speed(km, hours))) {
        printf("No result.\n");
        return 1;
    }
    printf("%.1f km/h\n", speed(km, hours));
    return 0;
}
