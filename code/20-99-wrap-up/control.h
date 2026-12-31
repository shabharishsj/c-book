#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>
#include "button.h"
#include "device.h"
#include "guard.h"
#include "heater.h"

/* The important part: thermometer, burner and buttons. It prints nothing and
   never waits. Nobody else may touch what is in here. */
struct control {
    struct thermostat thermostat;
    struct heater heater;
    struct guard guard;
    bool safe_mode;                     /* too many restarts: no heating */
    int missing;                        /* answers of the thermometer, in a row */
    struct button warmer;
    struct button colder;
    uint32_t last_ms;                   /* up to here, everything is done */
    uint32_t last_minute;
    uint32_t last_change;               /* of the settings */
    bool unsaved;
    uint32_t late;                      /* longest time that a round was late */
};

void control_start(struct control *c, struct settings settings, bool safe_mode, uint32_t now);

/* Once per millisecond, or as soon as possible after it. */
void control_step(struct control *c, uint32_t now);

/* All requests that are waiting. false: there was none. */
bool control_answer(struct control *c, uint32_t now);

#endif
