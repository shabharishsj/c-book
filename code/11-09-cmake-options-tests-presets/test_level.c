#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include "level.h"

int main(void)
{
    assert(level_percent(0, 2000) == 0);
    assert(level_percent(2000, 2000) == 100);
    assert(level_percent(1999, 2000) == 99);
    assert(level_percent(2100, 2000) == -1);
    assert(level_percent(5, 0) == -1);

    assert(pump_may_run(89, 90));
    assert(!pump_may_run(90, 90));
    assert(!pump_may_run(-1, 90));

    printf("level: all tests passed\n");
    return 0;
}
