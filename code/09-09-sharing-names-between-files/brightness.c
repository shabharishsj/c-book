#include "brightness.h"

static int brightness = 50;             /* nobody else can reach it */

int brightness_get(void)
{
    return brightness;
}

void brightness_set(int percent)
{
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }
    brightness = percent;
}
