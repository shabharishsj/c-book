#include "stats.h"

double stats_average(const double *values, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; i++) {
        sum += values[i];
    }
    return sum / count;
}
