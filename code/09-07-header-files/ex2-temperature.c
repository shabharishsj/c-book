#include <stdio.h>
#include "ex2-temperature.h"

static const char *const names[PLACE_COUNT] = {
    [PLACE_KITCHEN] = "kitchen", [PLACE_GARDEN] = "garden"
};

const char *place_name(enum place place)
{
    return names[place];
}

int reading_warmer(const struct reading *r, int tenths)
{
    return r->tenths + tenths;
}

void reading_print(const struct reading *r)
{
    printf("%s %d.%d\n", place_name(r->place), r->tenths / 10, r->tenths % 10);
}
