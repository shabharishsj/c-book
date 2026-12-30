#include "brightness.h"

static int brightness = 50;             /* nobody else can reach it */

int brightness_get(void)
{
    return brightness;
}

void brightness_set(int percent)
{
    brightness = percent < 0 ? 0 : percent > 100 ? 100 : percent;
}
