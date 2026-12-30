#ifndef DEVICE_H
#define DEVICE_H

#include <stdbool.h>
#include "history.h"

/* Minutes between two readings. The build can choose another value. */
#ifndef THERMOSTAT_INTERVAL
#define THERMOSTAT_INTERVAL 10
#endif

_Static_assert(THERMOSTAT_INTERVAL >= 1 && THERMOSTAT_INTERVAL <= 60,
               "THERMOSTAT_INTERVAL must be from 1 to 60");

/* All temperatures are in tenths of a degree. */
enum {
    START_ROOM = 180,
    START_TARGET = 200,
    TARGET_MIN = 50,
    TARGET_MAX = 300,
    FROST_TARGET = 80,
    HYSTERESIS = 5,             /* this much above and below the target */
    WARMING = 2,                /* per minute, with the heating on */
    COOLING = 1,                /* per minute, with the heating off */
    COLDEST = 50,               /* the room never gets colder */
    INTERVAL = THERMOSTAT_INTERVAL
};

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

/* What the user has chosen. This part survives a restart. */
struct settings {
    int target;
    enum mode mode;
};

struct thermostat {
    struct settings settings;
    int room;
    int minutes_on;
    int elapsed;                /* minutes since the start */
    bool heating;
    struct history history;
};

/* What can happen in one minute. Several are possible at the same time. */
enum event {
    EVENT_SWITCHED = 1u << 0,
    EVENT_STORED = 1u << 1
};

/* Lets one minute pass. Hands back what has happened, as EVENT_ flags. */
unsigned int thermostat_tick(struct thermostat *t);

/* false if the wish is not from 5 to 30 degrees. Then, *s stays as it is. */
bool settings_set_target(struct settings *s, double degrees);

/* "auto", "frost" or "off". */
const char *mode_name(enum mode mode);

#endif
