#include <stdbool.h>
#include <stdio.h>

static bool locked;

static bool take(void)
{
    bool ok = !locked;

    locked = true;
    return ok;
}

static void give(void)
{
    locked = false;
}

/* Plays a sensor. The second reading fails. */
static bool sensor(int *value)
{
    static int reading = 20;

    reading++;
    *value = reading;
    return reading != 22;
}

static bool read_sensor(int *value)
{
    bool ok = false;

    if (!take()) {
        printf("the bus is locked\n");
        return false;
    }
    ok = sensor(value);
    give();
    return ok;
}

int main(void)
{
    for (int i = 0; i < 4; i++) {
        int value = 0;

        if (read_sensor(&value)) {
            printf("%d\n", value);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
