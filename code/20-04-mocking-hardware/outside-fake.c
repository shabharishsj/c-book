#include "outside-fake.h"

#include <stdio.h>

struct outside outside;

void outside_reset(void)
{
    outside = (struct outside){.tenths = 50};
}

bool outside_read(int *tenths)
{
    outside.reads++;
    if (outside.is_sensor_broken) {
        return false;
    }
    *tenths = outside.tenths;
    return true;
}

void outside_siren(bool on)
{
    outside.siren = on;
}

bool outside_message(const char *text)
{
    outside.tries++;
    if (outside.is_network_down) {
        return false;
    }
    outside.messages++;
    snprintf(outside.last_message, sizeof outside.last_message, "%s", text);
    return true;
}

uint32_t outside_now_s(void)
{
    return outside.now_s;
}
