#include "level.h"

int level_percent(int litres, int size)
{
    if (size <= 0 || litres < 0 || litres > size) {
        return -1;
    }
    return (int)((long long)litres * 100 / size);
}

bool pump_may_run(int percent, int limit)
{
    return percent >= 0 && percent < limit;
}
