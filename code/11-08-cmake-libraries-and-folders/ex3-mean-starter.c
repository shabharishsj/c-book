#include "ex3-mean-starter.h"

#include <stddef.h>

/* No division by zero: at least 1. */
int limit(int x)
{
    return x < 1 ? 1 : x;
}

double mean(const int *list, size_t count)
{
    int sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum / limit((int)count);
}
