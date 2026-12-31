#undef NDEBUG
#include <assert.h>

#include "stats.h"

int main(void)
{
    const double values[] = {2.0, 4.0};

    assert(stats_average(values, 2) == 3.0);
    assert(stats_average(values, 1) == 2.0);
    return 0;
}
