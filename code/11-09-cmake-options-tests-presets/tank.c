#include <stdio.h>

#include "level.h"

#ifndef TANK_LIMIT
#define TANK_LIMIT 90
#endif

int main(void)
{
    int litres = 1700;
    int percent = level_percent(litres, 2000);

#ifdef TANK_GALLONS
    printf("%.0f gallons, ", litres * 0.264172);
#else
    printf("%d litres, ", litres);
#endif
    printf("%d percent, limit %d: pump %s\n", percent, TANK_LIMIT,
           pump_may_run(percent, TANK_LIMIT) ? "on" : "off");
    return 0;
}
