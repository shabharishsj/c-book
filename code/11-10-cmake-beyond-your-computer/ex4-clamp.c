#include "ex4-clamp.h"

int clamp(int x, int low, int high)
{
    if (x < low) {
        return low;
    }
    return x > high ? high : x;
}
