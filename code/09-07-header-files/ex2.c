#include <stdio.h>
#include "ex2-temperature.h"

int main(void)
{
    struct reading r = {.place = PLACE_KITCHEN, .tenths = 215};

    reading_print(&r);
    r.tenths = reading_warmer(&r, 10);
    reading_print(&r);
    printf("%s\n", place_name(PLACE_GARDEN));
    return 0;
}
