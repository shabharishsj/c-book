#include "sensor-bad.h"
#include <stdbool.h>
#include <stdint.h>

int main(void)
{
    uint16_t v = 0;

    return sensor_read(&v) ? v : -1;
}
