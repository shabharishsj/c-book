#include "climate.h"

#include <math.h>

double dew_point(double temperature, double humidity)
{
    double x = log(humidity / 100.0)
        + 17.62 * temperature / (243.12 + temperature);

    return 243.12 * x / (17.62 - x);
}
