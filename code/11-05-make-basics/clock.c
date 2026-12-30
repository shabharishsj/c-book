#include "clock.h"

int minutes(int hours)
{
    return hours * 6;           /* BROKEN: an hour has 60 minutes */
}
