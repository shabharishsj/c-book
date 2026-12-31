#include "parking.h"

#define FREE_MINUTES          15    /* enough to bring a child to school */
#define HALF_HOUR_CENTS       80
#define DAY_MAXIMUM_CENTS   1200
#define WEEKEND_CENTS        500    /* the whole day, however long */

static bool is_weekend(enum weekday day)
{
    return day == SATURDAY || day == SUNDAY;
}

/* A half hour that has begun counts in full. */
static int started_half_hours(int minutes)
{
    return (minutes + 29) / 30;
}

int parking_price_cents(int minutes, enum weekday day, bool is_resident)
{
    if (is_resident || minutes <= FREE_MINUTES) {
        return 0;
    }
    if (is_weekend(day)) {
        return WEEKEND_CENTS;
    }

    int price = started_half_hours(minutes - FREE_MINUTES) * HALF_HOUR_CENTS;

    return price < DAY_MAXIMUM_CENTS ? price : DAY_MAXIMUM_CENTS;
}
