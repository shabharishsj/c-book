#include <stdbool.h>
#include <stdint.h>
#include "sensor-bad.h"

int lucky(void)
{
    uint16_t v = 0;

    return sensor_read(&v) ? v : -1;
}
