#include <stdbool.h>
#include <stdio.h>

#include "log.h"

enum { TRIES = 3 };

/* Plays a sensor that is disturbed. */
static bool read_sensor(int *raw)
{
    *raw = 2000;
    return false;
}

static double measure(void)
{
    int raw = 0;

    for (int i = 1; i <= TRIES; i++) {
        if (read_sensor(&raw)) {
            return raw / 10.0;
        }
        log_warn("sensor did not answer, attempt %d of %d", i, TRIES);
    }
    log_error("no answer, using raw value %d", raw);
    return raw / 10.0;
}

int main(void)
{
    log_set_output(stdout);
    log_debug("not shown, because the level is LOG_INFO at the start");
    printf("sent: %.1f degrees\n", measure());
    return 0;
}
