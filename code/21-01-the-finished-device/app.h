#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

#include "alarm.h"
#include "command.h"
#include "samples.h"

/* A build for experiments can choose shorter times. */
#ifndef SAMPLE_MS
#define SAMPLE_MS 1000
#endif
#ifndef ALARM_MS
#define ALARM_MS 600000
#endif

enum {
    LOWER = 20,                 /**< tenths of a degree: vaccines must not freeze */
    MISSING_MAX = 3             /**< so many missing answers in a row are bad */
};

/** The whole device, without its hardware. */
struct app {
    struct samples samples;
    struct alarm alarm;
    struct line line;
    int upper;
    int missing;                /**< missing answers of the thermometer, in a row */
    uint32_t last_sample_ms;
};

void app_start(struct app *a, bool by_watchdog, uint32_t now_ms);

/** One round. Never waits. @return false if there was nothing to do. */
bool app_step(struct app *a, uint32_t now_ms);

#endif
