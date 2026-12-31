#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const char *broken = "heating";

static bool on(const char *name)
{
    if (strcmp(name, broken) == 0) {
        printf("%s: broken\n", name);
        return false;
    }
    printf("%s on\n", name);
    return true;
}

static void off(const char *name)
{
    printf("%s off\n", name);
}

static bool greenhouse_start(void)
{
    if (!on("water")) {
        return false;
    }
    if (!on("lamp")) {
        goto water_off;
    }
    if (!on("fan")) {
        goto lamp_off;
    }
    if (!on("heating")) {
        goto fan_off;
    }
    return true;

fan_off:
    off("fan");
lamp_off:
    off("lamp");
water_off:
    off("water");
    return false;
}

int main(void)
{
    printf("%s\n", greenhouse_start() ? "started" : "not started");
    return 0;
}
