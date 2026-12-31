#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>
#include "board.h"
#include "button.h"
#include "device.h"
#include "heater.h"

enum { APP_LINE = 40 };

/* Everything that the program remembers. */
struct app {
    struct thermostat thermostat;
    struct heater heater;
    bool safe_mode;                     /* too many restarts: no heating */
    bool forgotten;                     /* the past does not count any more */
    uint32_t started;
    bool sensor_ok;                     /* the thermometer has answered last time */
    struct button warmer;
    struct button colder;
    uint32_t last_ms;                   /* up to here, the buttons were looked at */
    uint32_t last_minute;               /* when the last minute began, in ms */
    uint32_t last_change;               /* of the settings */
    bool unsaved;
    char line[APP_LINE + 1];
    int length;
    bool too_long;
};

void app_start(struct app *a, struct board_past past);

/* One round of the main loop. Never waits. false: there was nothing to do. */
bool app_round(struct app *a);

#endif
